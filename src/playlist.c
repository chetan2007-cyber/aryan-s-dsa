#include "playlist.h"
#include "favourites.h"
#include "utils.h"

void pm_init(PlaylistManager *pm) {
    if (!pm) return;
    pm->head = NULL;
    pm->count = 0;
    pm->next_id = 1;
}

static void playlist_free_nodes(Playlist *pl) {
    if (!pl) return;
    PlaylistSongNode *curr = pl->head;
    while (curr) {
        PlaylistSongNode *next = curr->next;
        free(curr);
        curr = next;
    }
    pl->head = NULL;
    pl->tail = NULL;
    pl->count = 0;
}

void pm_free(PlaylistManager *pm) {
    if (!pm) return;
    Playlist *curr = pm->head;
    while (curr) {
        Playlist *next = curr->next;
        playlist_free_nodes(curr);
        free(curr);
        curr = next;
    }
    pm->head = NULL;
    pm->count = 0;
    pm->next_id = 1;
}

Playlist *pm_find_by_id(const PlaylistManager *pm, int playlist_id) {
    if (!pm) return NULL;
    Playlist *curr = pm->head;
    while (curr) {
        if (curr->id == playlist_id) return curr;
        curr = curr->next;
    }
    return NULL;
}

Playlist *pm_find_by_name(const PlaylistManager *pm, const char *name) {
    if (!pm || !name) return NULL;
    Playlist *curr = pm->head;
    while (curr) {
        if (str_casecmp(curr->name, name) == 0) return curr;
        curr = curr->next;
    }
    return NULL;
}

/* Create a new playlist (explicit_id > 0 is used when loading from file) */
Playlist *pm_create_playlist(PlaylistManager *pm, const char *name, int explicit_id) {
    if (!pm || !name || name[0] == '\0') return NULL;
    if (pm_find_by_name(pm, name) != NULL) return NULL;

    Playlist *pl = (Playlist *)malloc(sizeof(Playlist));
    if (!pl) return NULL;

    if (explicit_id > 0) {
        if (pm_find_by_id(pm, explicit_id) != NULL) {
            free(pl);
            return NULL;
        }
        pl->id = explicit_id;
        if (explicit_id >= pm->next_id) pm->next_id = explicit_id + 1;
    } else {
        pl->id = pm->next_id++;
    }

    str_copy_safe(pl->name, name, MAX_NAME_LEN);
    pl->head = NULL;
    pl->tail = NULL;
    pl->count = 0;
    pl->next = NULL;

    if (!pm->head) {
        pm->head = pl;
    } else {
        Playlist *tail = pm->head;
        while (tail->next) tail = tail->next;
        tail->next = pl;
    }
    pm->count++;
    return pl;
}

int pm_delete_playlist(PlaylistManager *pm, int playlist_id) {
    if (!pm) return 0;
    Playlist *curr = pm->head;
    Playlist *prev = NULL;
    while (curr) {
        if (curr->id == playlist_id) {
            if (prev) prev->next = curr->next;
            else pm->head = curr->next;
            playlist_free_nodes(curr);
            free(curr);
            pm->count--;
            return 1;
        }
        prev = curr;
        curr = curr->next;
    }
    return 0;
}

int pm_rename_playlist(PlaylistManager *pm, int playlist_id, const char *new_name) {
    if (!pm || !new_name || new_name[0] == '\0') return 0;
    Playlist *target = pm_find_by_id(pm, playlist_id);
    if (!target) return 0;

    Playlist *existing = pm_find_by_name(pm, new_name);
    if (existing && existing->id != playlist_id) return -1; /* Duplicate name */

    str_copy_safe(target->name, new_name, MAX_NAME_LEN);
    return 1;
}

int playlist_contains_song(const Playlist *pl, int song_id) {
    return playlist_find_song_node(pl, song_id) != NULL;
}

PlaylistSongNode *playlist_find_song_node(const Playlist *pl, int song_id) {
    if (!pl) return NULL;
    PlaylistSongNode *curr = pl->head;
    while (curr) {
        if (curr->song_id == song_id) return curr;
        curr = curr->next;
    }
    return NULL;
}

/* Append song ID to the Doubly Linked List of a playlist.
   Prevents duplicates. Time Complexity: O(n) duplicate check + O(1) tail insert. */
int playlist_add_song(Playlist *pl, int song_id) {
    if (!pl) return 0;
    if (playlist_contains_song(pl, song_id)) return -1; /* Duplicate */

    PlaylistSongNode *node = (PlaylistSongNode *)malloc(sizeof(PlaylistSongNode));
    if (!node) return 0;

    node->song_id = song_id;
    node->prev = pl->tail;
    node->next = NULL;

    if (!pl->head) {
        pl->head = node;
        pl->tail = node;
    } else {
        pl->tail->next = node;
        pl->tail = node;
    }
    pl->count++;
    return 1;
}

/* Remove a song from the Doubly Linked List cleanly updating prev/next links.
   Time Complexity: O(n) search + O(1) unlink. */
int playlist_remove_song(Playlist *pl, int song_id) {
    if (!pl) return 0;
    PlaylistSongNode *curr = playlist_find_song_node(pl, song_id);
    if (!curr) return 0;

    if (curr->prev) {
        curr->prev->next = curr->next;
    } else {
        pl->head = curr->next;
    }
    if (curr->next) {
        curr->next->prev = curr->prev;
    } else {
        pl->tail = curr->prev;
    }
    free(curr);
    pl->count--;
    return 1;
}

void pm_remove_song_from_all(PlaylistManager *pm, int song_id) {
    if (!pm) return;
    Playlist *curr = pm->head;
    while (curr) {
        playlist_remove_song(curr, song_id);
        curr = curr->next;
    }
}

int playlist_total_duration_sec(const Playlist *pl, const MusicLibrary *lib, const HashTable *ht) {
    int total = 0;
    if (!pl) return 0;
    PlaylistSongNode *curr = pl->head;
    while (curr) {
        SongNode *sn = library_find_by_id(lib, ht, curr->song_id);
        if (sn) total += song_total_seconds(&sn->data);
        curr = curr->next;
    }
    return total;
}

void pm_display_all(const PlaylistManager *pm, const MusicLibrary *lib, const HashTable *ht) {
    if (!pm || pm->count == 0) {
        ui_print_info("No playlists created yet.");
        return;
    }
    printf("\n%s%-4s %-28s %-8s %-12s%s\n",
           CLR_ACCENT, "ID", "PLAYLIST NAME", "SONGS", "DURATION", CLR_RESET);
    ui_print_divider('-', 56);
    Playlist *curr = pm->head;
    while (curr) {
        char dur[32];
        format_duration(playlist_total_duration_sec(curr, lib, ht), dur, sizeof(dur));
        printf("%-4d %-28.28s %-8d %-12s\n", curr->id, curr->name, curr->count, dur);
        curr = curr->next;
    }
    ui_print_divider('-', 56);
    printf("  Total playlists: %d\n", pm->count);
}

void playlist_display_songs(const Playlist *pl, const MusicLibrary *lib,
                            const HashTable *ht, const FavouritesList *favs) {
    if (!pl) return;
    printf("\n  %s%sPlaylist:%s %s (ID %d)\n", CLR_BOLD, CLR_ACCENT, CLR_RESET, pl->name, pl->id);
    if (pl->count == 0) {
        ui_print_info("This playlist is empty.");
        return;
    }
    printf("\n");
    print_song_table_header();
    PlaylistSongNode *curr = pl->head;
    while (curr) {
        SongNode *sn = library_find_by_id(lib, ht, curr->song_id);
        if (sn) {
            int is_fav = favs ? fav_is_favourite(favs, sn->data.id) : 0;
            print_song_row(&sn->data, is_fav);
        }
        curr = curr->next;
    }
    ui_print_divider('-', 79);
    char dur[32];
    format_duration(playlist_total_duration_sec(pl, lib, ht), dur, sizeof(dur));
    printf("  Songs: %d  |  Total duration: %s\n", pl->count, dur);
}
