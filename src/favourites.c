#include "favourites.h"
#include "utils.h"

void fav_init(FavouritesList *favs) {
    if (!favs) return;
    favs->head = NULL;
    favs->count = 0;
}

void fav_free(FavouritesList *favs) {
    if (!favs) return;
    FavNode *curr = favs->head;
    while (curr) {
        FavNode *next = curr->next;
        free(curr);
        curr = next;
    }
    favs->head = NULL;
    favs->count = 0;
}

int fav_is_favourite(const FavouritesList *favs, int song_id) {
    if (!favs) return 0;
    FavNode *curr = favs->head;
    while (curr) {
        if (curr->song_id == song_id) return 1;
        curr = curr->next;
    }
    return 0;
}

int fav_add(FavouritesList *favs, int song_id) {
    if (!favs) return 0;
    if (fav_is_favourite(favs, song_id)) return -1; /* Already favourite */

    FavNode *node = (FavNode *)malloc(sizeof(FavNode));
    if (!node) return 0;
    node->song_id = song_id;
    node->next = NULL;

    if (!favs->head) {
        favs->head = node;
    } else {
        FavNode *tail = favs->head;
        while (tail->next) tail = tail->next;
        tail->next = node;
    }
    favs->count++;
    return 1;
}

int fav_remove(FavouritesList *favs, int song_id) {
    if (!favs) return 0;
    FavNode *curr = favs->head;
    FavNode *prev = NULL;
    while (curr) {
        if (curr->song_id == song_id) {
            if (prev) prev->next = curr->next;
            else favs->head = curr->next;
            free(curr);
            favs->count--;
            return 1;
        }
        prev = curr;
        curr = curr->next;
    }
    return 0;
}

void fav_display_all(const FavouritesList *favs, const MusicLibrary *lib, const HashTable *ht) {
    if (!favs || favs->count == 0) {
        ui_print_info("No favourite songs yet.");
        return;
    }
    printf("\n");
    print_song_table_header();
    FavNode *curr = favs->head;
    int total_sec = 0;
    while (curr) {
        SongNode *sn = library_find_by_id(lib, ht, curr->song_id);
        if (sn) {
            print_song_row(&sn->data, 1);
            total_sec += song_total_seconds(&sn->data);
        }
        curr = curr->next;
    }
    ui_print_divider('-', 79);
    char dur[32];
    format_duration(total_sec, dur, sizeof(dur));
    printf("  Total favourites: %d  |  Total duration: %s\n", favs->count, dur);
}
