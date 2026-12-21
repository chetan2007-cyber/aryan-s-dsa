#include "history.h"
#include "search_sort.h"
#include "favourites.h"
#include "utils.h"

/* ---------------- Recently Played Stack (LIFO) ---------------- */

void history_init(HistoryStack *hs, int capacity) {
    if (!hs) return;
    hs->top = NULL;
    hs->count = 0;
    hs->capacity = (capacity > 0) ? capacity : MAX_HISTORY_SIZE;
}

void history_free(HistoryStack *hs) {
    history_clear(hs);
}

void history_clear(HistoryStack *hs) {
    if (!hs) return;
    HistoryNode *curr = hs->top;
    while (curr) {
        HistoryNode *next = curr->next;
        free(curr);
        curr = next;
    }
    hs->top = NULL;
    hs->count = 0;
}

/* Push a played song onto the top of the Stack.
   If capacity is reached, drops the oldest bottom node.
   Time Complexity: O(1) normal push. */
int history_push(HistoryStack *hs, int song_id, const char *timestamp) {
    if (!hs) return 0;

    HistoryNode *node = (HistoryNode *)malloc(sizeof(HistoryNode));
    if (!node) return 0;

    node->song_id = song_id;
    if (timestamp && timestamp[0] != '\0') {
        str_copy_safe(node->timestamp, timestamp, MAX_TIME_LEN);
    } else {
        get_current_timestamp(node->timestamp, MAX_TIME_LEN);
    }
    node->next = hs->top;
    hs->top = node;
    hs->count++;

    /* Trim oldest entry at bottom if stack exceeds capacity */
    if (hs->count > hs->capacity) {
        HistoryNode *curr = hs->top;
        while (curr->next && curr->next->next) {
            curr = curr->next;
        }
        if (curr->next) {
            free(curr->next);
            curr->next = NULL;
            hs->count--;
        }
    }
    return 1;
}

/* Pop most recently played entry from top of Stack. Time Complexity: O(1). */
int history_pop(HistoryStack *hs, int *out_song_id, char *out_timestamp, size_t ts_size) {
    if (!hs || !hs->top) return 0;
    HistoryNode *node = hs->top;
    if (out_song_id) *out_song_id = node->song_id;
    if (out_timestamp && ts_size > 0) {
        str_copy_safe(out_timestamp, node->timestamp, ts_size);
    }
    hs->top = node->next;
    free(node);
    hs->count--;
    return 1;
}

int history_peek(const HistoryStack *hs, int *out_song_id, char *out_timestamp, size_t ts_size) {
    if (!hs || !hs->top) return 0;
    if (out_song_id) *out_song_id = hs->top->song_id;
    if (out_timestamp && ts_size > 0) {
        str_copy_safe(out_timestamp, hs->top->timestamp, ts_size);
    }
    return 1;
}

/* Remove all occurrences of a deleted song from history */
void history_remove_song(HistoryStack *hs, int song_id) {
    if (!hs) return;
    HistoryNode *curr = hs->top;
    HistoryNode *prev = NULL;
    while (curr) {
        if (curr->song_id == song_id) {
            HistoryNode *del = curr;
            if (prev) prev->next = curr->next;
            else hs->top = curr->next;
            curr = curr->next;
            free(del);
            hs->count--;
        } else {
            prev = curr;
            curr = curr->next;
        }
    }
}

void history_display(const HistoryStack *hs, const MusicLibrary *lib, const HashTable *ht) {
    if (!hs || !hs->top) {
        ui_print_info("Listening history is empty. Play a song to record history.");
        return;
    }
    printf("\n%s%-4s %-4s %-24s %-18s %-20s%s\n",
           CLR_ACCENT, "#", "ID", "TITLE", "ARTIST", "PLAYED AT", CLR_RESET);
    ui_print_divider('-', 76);

    HistoryNode *curr = hs->top;
    int idx = 1;
    while (curr) {
        SongNode *sn = library_find_by_id(lib, ht, curr->song_id);
        if (sn) {
            printf("%-4d %-4d %-24.24s %-18.18s %-20s\n",
                   idx, sn->data.id, sn->data.title, sn->data.artist, curr->timestamp);
        } else {
            printf("%-4d %-4d %-24s %-18s %-20s\n",
                   idx, curr->song_id, "(Removed Song)", "-", curr->timestamp);
        }
        curr = curr->next;
        idx++;
    }
    ui_print_divider('-', 76);
    printf("  Total history entries (Stack size): %d / %d  (Top = Most Recent)\n",
           hs->count, hs->capacity);
}

/* Display top N most frequently played songs using Insertion Sort */
void history_display_most_played(const MusicLibrary *lib, const FavouritesList *favs, int top_n) {
    if (!lib || lib->count == 0) {
        ui_print_info("Library is empty.");
        return;
    }
    int n = 0;
    Song **arr = collect_song_array(lib, &n);
    if (!arr || n == 0) {
        free(arr);
        ui_print_error("Failed to allocate memory for ranking.");
        return;
    }
    sort_insertion(arr, n, SORT_BY_PLAYS, NULL, NULL);

    int limit = (top_n > 0 && top_n < n) ? top_n : n;
    printf("\n");
    print_song_table_header();
    for (int i = 0; i < limit; i++) {
        int is_fav = favs ? fav_is_favourite(favs, arr[i]->id) : 0;
        print_song_row(arr[i], is_fav);
    }
    ui_print_divider('-', 79);
    free(arr);
}

/* ---------------- Undo Deleted Songs Stack (LIFO) ---------------- */

void undo_init(UndoStack *us) {
    if (!us) return;
    us->top = NULL;
    us->count = 0;
}

void undo_free(UndoStack *us) {
    undo_clear(us);
}

void undo_clear(UndoStack *us) {
    if (!us) return;
    UndoNode *curr = us->top;
    while (curr) {
        UndoNode *next = curr->next;
        free(curr);
        curr = next;
    }
    us->top = NULL;
    us->count = 0;
}

int undo_push(UndoStack *us, const Song *song) {
    if (!us || !song) return 0;
    UndoNode *node = (UndoNode *)malloc(sizeof(UndoNode));
    if (!node) return 0;
    node->song = *song;
    node->next = us->top;
    us->top = node;
    us->count++;
    return 1;
}

int undo_pop(UndoStack *us, Song *out_song) {
    if (!us || !us->top) return 0;
    UndoNode *node = us->top;
    if (out_song) *out_song = node->song;
    us->top = node->next;
    free(node);
    us->count--;
    return 1;
}

int undo_peek(const UndoStack *us, Song *out_song) {
    if (!us || !us->top) return 0;
    if (out_song) *out_song = us->top->song;
    return 1;
}
