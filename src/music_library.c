#include "music_library.h"
#include "favourites.h"
#include "utils.h"

/* Initialize an empty Singly Linked List for the Music Library */
void library_init(MusicLibrary *lib) {
    if (!lib) return;
    lib->head = NULL;
    lib->tail = NULL;
    lib->count = 0;
    lib->next_id = 1;
}

/* Free every SongNode in the Singly Linked List and reset Hash Table */
void library_free(MusicLibrary *lib, HashTable *ht) {
    if (ht) {
        hash_free(ht);
    }
    if (!lib) return;
    SongNode *curr = lib->head;
    while (curr) {
        SongNode *next = curr->next;
        free(curr);
        curr = next;
    }
    lib->head = NULL;
    lib->tail = NULL;
    lib->count = 0;
    lib->next_id = 1;
}

/* Validate Song fields before insertion or loading */
int library_validate_song(const Song *song) {
    if (!song) return 0;
    if (song->title[0] == '\0') return 0;
    if (song->artist[0] == '\0') return 0;
    if (song->duration_min < 0 || song->duration_min > 300) return 0;
    if (song->duration_sec < 0 || song->duration_sec > 59) return 0;
    if (song->duration_min == 0 && song->duration_sec == 0) return 0;
    if (song->play_count < 0) return 0;
    return 1;
}

/* Check duplicate song by Title + Artist (case-insensitive).
   Pass ignore_id > 0 when updating an existing song. */
int library_is_duplicate(const MusicLibrary *lib, const char *title, const char *artist, int ignore_id) {
    if (!lib || !title || !artist) return 0;
    SongNode *curr = lib->head;
    while (curr) {
        if (curr->data.id != ignore_id &&
            str_casecmp(curr->data.title, title) == 0 &&
            str_casecmp(curr->data.artist, artist) == 0) {
            return 1;
        }
        curr = curr->next;
    }
    return 0;
}

/* Insert a song at the tail of the Singly Linked List and index in Hash Table.
   If auto_id != 0, assigns lib->next_id; otherwise preserves song->id (for load/undo).
   Time Complexity: O(1) insertion with tail pointer + O(1) average hash insert. */
SongNode *library_insert_song(MusicLibrary *lib, HashTable *ht, const Song *song, int auto_id) {
    if (!lib || !song) return NULL;
    if (!library_validate_song(song)) return NULL;

    SongNode *node = (SongNode *)malloc(sizeof(SongNode));
    if (!node) {
        return NULL;
    }
    node->data = *song;
    node->next = NULL;

    if (auto_id) {
        node->data.id = lib->next_id++;
    } else {
        if (node->data.id <= 0) {
            free(node);
            return NULL;
        }
        /* Reject duplicate Song ID */
        if (library_find_by_id(lib, ht, node->data.id) != NULL) {
            free(node);
            return NULL;
        }
        if (node->data.id >= lib->next_id) {
            lib->next_id = node->data.id + 1;
        }
    }

    /* Synchronize with Hash Table first so allocation failure rolls back cleanly */
    if (ht && !hash_insert(ht, node->data.id, node)) {
        free(node);
        return NULL;
    }

    if (!lib->head) {
        lib->head = node;
        lib->tail = node;
    } else {
        lib->tail->next = node;
        lib->tail = node;
    }
    lib->count++;
    return node;
}

/* Delete song by ID from Singly Linked List and Hash Table.
   Optionally copies deleted Song struct into deleted_out (for Undo Stack).
   Time Complexity: O(n) for Singly Linked List unlink + O(1) avg Hash Table delete. */
int library_delete_song(MusicLibrary *lib, HashTable *ht, int song_id, Song *deleted_out) {
    if (!lib) return 0;
    SongNode *curr = lib->head;
    SongNode *prev = NULL;

    while (curr) {
        if (curr->data.id == song_id) {
            if (deleted_out) {
                *deleted_out = curr->data;
            }
            if (ht) {
                hash_delete(ht, song_id);
            }
            if (prev) {
                prev->next = curr->next;
            } else {
                lib->head = curr->next;
            }
            if (curr == lib->tail) {
                lib->tail = prev;
            }
            free(curr);
            lib->count--;
            return 1;
        }
        prev = curr;
        curr = curr->next;
    }
    return 0;
}

/* Fast lookup using Hash Table (falls back to linear scan if ht is NULL) */
SongNode *library_find_by_id(const MusicLibrary *lib, const HashTable *ht, int song_id) {
    if (ht) {
        return hash_search(ht, song_id, NULL, NULL);
    }
    return library_find_linear_by_id(lib, song_id);
}

/* Classic Linear Search by ID across Singly Linked List: O(n) */
SongNode *library_find_linear_by_id(const MusicLibrary *lib, int song_id) {
    if (!lib) return NULL;
    SongNode *curr = lib->head;
    while (curr) {
        if (curr->data.id == song_id) {
            return curr;
        }
        curr = curr->next;
    }
    return NULL;
}

/* Update existing song metadata in place (pointer in Hash Table stays valid) */
int library_update_song(MusicLibrary *lib, const HashTable *ht, int song_id,
                        const char *title, const char *artist, const char *album,
                        const char *genre, int min, int sec) {
    SongNode *node = library_find_by_id(lib, ht, song_id);
    if (!node) return 0;

    if (title && title[0] != '\0')   str_copy_safe(node->data.title, title, MAX_TITLE_LEN);
    if (artist && artist[0] != '\0') str_copy_safe(node->data.artist, artist, MAX_ARTIST_LEN);
    if (album && album[0] != '\0')   str_copy_safe(node->data.album, album, MAX_ALBUM_LEN);
    if (genre && genre[0] != '\0')   str_copy_safe(node->data.genre, genre, MAX_GENRE_LEN);
    if (min >= 0 && sec >= 0 && sec <= 59 && (min > 0 || sec > 0)) {
        node->data.duration_min = min;
        node->data.duration_sec = sec;
    }
    return 1;
}

int library_total_duration_sec(const MusicLibrary *lib) {
    int total = 0;
    if (!lib) return 0;
    SongNode *curr = lib->head;
    while (curr) {
        total += song_total_seconds(&curr->data);
        curr = curr->next;
    }
    return total;
}

/* Populate 12 curated sample songs on genuine first launch */
void library_load_sample_data(MusicLibrary *lib, HashTable *ht) {
    static const Song samples[] = {
        {1,  "Perfect",         "Ed Sheeran",      "Divide",          "Pop",        4, 23, 8},
        {2,  "Blinding Lights", "The Weeknd",      "After Hours",     "Synth-pop",  3, 20, 15},
        {3,  "Shape of You",    "Ed Sheeran",      "Divide",          "Pop",        3, 53, 12},
        {4,  "Believer",        "Imagine Dragons", "Evolve",          "Rock",       3, 24, 9},
        {5,  "Starboy",         "The Weeknd",      "Starboy",         "Pop",        3, 50, 7},
        {6,  "Night Changes",   "One Direction",   "Four",            "Pop",        3, 46, 5},
        {7,  "Counting Stars",  "OneRepublic",     "Native",          "Pop",        4, 17, 6},
        {8,  "Heat Waves",      "Glass Animals",   "Dreamland",       "Indie",      3, 58, 11},
        {9,  "Let Her Go",      "Passenger",       "All the Little",  "Folk",       4, 12, 4},
        {10, "Faded",           "Alan Walker",     "Different World", "Electronic", 3, 32, 10},
        {11, "Levitating",      "Dua Lipa",        "Future Nostalgia","Pop",        3, 23, 6},
        {12, "Yellow",          "Coldplay",        "Parachutes",      "Alt-Rock",   4, 26, 7}
    };

    int count = (int)(sizeof(samples) / sizeof(samples[0]));
    for (int i = 0; i < count; i++) {
        library_insert_song(lib, ht, &samples[i], 1);
    }
}

/* Traverse Singly Linked List and print all songs in aligned columns */
void library_display_all(const MusicLibrary *lib, const FavouritesList *favs) {
    if (!lib || lib->count == 0) {
        ui_print_info("Your music library is empty. Add songs to get started.");
        return;
    }
    printf("\n");
    print_song_table_header();
    SongNode *curr = lib->head;
    while (curr) {
        int is_fav = favs ? fav_is_favourite(favs, curr->data.id) : 0;
        print_song_row(&curr->data, is_fav);
        curr = curr->next;
    }
    ui_print_divider('-', 79);

    char dur[32];
    format_duration(library_total_duration_sec(lib), dur, sizeof(dur));
    printf("  Total songs: %d  |  Total duration: %s\n", lib->count, dur);
}
