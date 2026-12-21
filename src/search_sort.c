#include "search_sort.h"
#include "favourites.h"
#include "utils.h"

/* Hash-based Search by Song ID: O(1) average, O(n) worst case */
SongNode *search_by_id_hash(const HashTable *ht, int song_id,
                            int *out_bucket, int *out_probes) {
    return hash_search(ht, song_id, out_bucket, out_probes);
}

/* Linear Search across Singly Linked List: O(n) */
int search_linear(const MusicLibrary *lib, const FavouritesList *favs,
                  SearchField field, const char *query, int print_results) {
    if (!lib || !query || query[0] == '\0') return 0;

    int found = 0;
    SongNode *curr = lib->head;

    while (curr) {
        int match = 0;
        switch (field) {
            case SEARCH_BY_TITLE:
                match = str_contains_ci(curr->data.title, query);
                break;
            case SEARCH_BY_ARTIST:
                match = str_contains_ci(curr->data.artist, query);
                break;
            case SEARCH_BY_ALBUM:
                match = str_contains_ci(curr->data.album, query);
                break;
            case SEARCH_BY_GENRE:
                match = str_contains_ci(curr->data.genre, query);
                break;
            default:
                break;
        }
        if (match) {
            if (print_results && found == 0) {
                printf("\n");
                print_song_table_header();
            }
            if (print_results) {
                int is_fav = favs ? fav_is_favourite(favs, curr->data.id) : 0;
                print_song_row(&curr->data, is_fav);
            }
            found++;
        }
        curr = curr->next;
    }

    if (print_results) {
        if (found > 0) {
            ui_print_divider('-', 79);
            printf("  Found %d matching song(s) using Linear Search (scanned %d nodes).\n",
                   found, lib->count);
        } else {
            ui_print_warning("No songs matched your search query.");
        }
    }
    return found;
}

/* Copy Song pointers from Singly Linked List into a dynamic array for sorting */
Song **collect_song_array(const MusicLibrary *lib, int *out_count) {
    if (out_count) *out_count = 0;
    if (!lib || lib->count == 0) return NULL;

    Song **arr = (Song **)malloc((size_t)lib->count * sizeof(Song *));
    if (!arr) return NULL;

    int idx = 0;
    SongNode *curr = lib->head;
    while (curr && idx < lib->count) {
        arr[idx++] = &curr->data;
        curr = curr->next;
    }
    if (out_count) *out_count = idx;
    return arr;
}

/* Returns > 0 if 'a' should appear after 'b' under the chosen SortField */
static int compare_songs(const Song *a, const Song *b, SortField field) {
    switch (field) {
        case SORT_BY_TITLE: {
            int cmp = str_casecmp(a->title, b->title);
            return (cmp != 0) ? cmp : (a->id - b->id);
        }
        case SORT_BY_ARTIST: {
            int cmp = str_casecmp(a->artist, b->artist);
            return (cmp != 0) ? cmp : str_casecmp(a->title, b->title);
        }
        case SORT_BY_DURATION: {
            int da = song_total_seconds(a);
            int db = song_total_seconds(b);
            return (da != db) ? (da - db) : str_casecmp(a->title, b->title);
        }
        case SORT_BY_PLAYS: {
            /* Descending order: most played comes first */
            if (a->play_count != b->play_count) {
                return b->play_count - a->play_count;
            }
            return str_casecmp(a->title, b->title);
        }
        default:
            return 0;
    }
}

/* Bubble Sort with early-exit optimization.
   Time Complexity: Best O(n), Average/Worst O(n^2), Space O(1). */
void sort_bubble(Song **arr, int n, SortField field, int *out_comps, int *out_swaps) {
    int comps = 0, swaps = 0;
    if (!arr || n <= 1) {
        if (out_comps) *out_comps = 0;
        if (out_swaps) *out_swaps = 0;
        return;
    }
    for (int i = 0; i < n - 1; i++) {
        int swapped = 0;
        for (int j = 0; j < n - i - 1; j++) {
            comps++;
            if (compare_songs(arr[j], arr[j + 1], field) > 0) {
                Song *tmp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = tmp;
                swaps++;
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
    if (out_comps) *out_comps = comps;
    if (out_swaps) *out_swaps = swaps;
}

/* Insertion Sort (stable).
   Time Complexity: Best O(n), Average/Worst O(n^2), Space O(1). */
void sort_insertion(Song **arr, int n, SortField field, int *out_comps, int *out_swaps) {
    int comps = 0, swaps = 0;
    if (!arr || n <= 1) {
        if (out_comps) *out_comps = 0;
        if (out_swaps) *out_swaps = 0;
        return;
    }
    for (int i = 1; i < n; i++) {
        Song *key = arr[i];
        int j = i - 1;
        while (j >= 0) {
            comps++;
            if (compare_songs(arr[j], key, field) > 0) {
                arr[j + 1] = arr[j];
                swaps++;
                j--;
            } else {
                break;
            }
        }
        arr[j + 1] = key;
    }
    if (out_comps) *out_comps = comps;
    if (out_swaps) *out_swaps = swaps;
}

/* Sort a temporary snapshot and display results cleanly */
void display_sorted_songs(const MusicLibrary *lib, const FavouritesList *favs,
                          SortField field) {
    if (!lib || lib->count == 0) {
        ui_print_info("Your music library is empty. Nothing to sort.");
        return;
    }
    int n = 0;
    Song **arr = collect_song_array(lib, &n);
    if (!arr) {
        ui_print_error("Memory allocation failed while sorting.");
        return;
    }

    int comps = 0, swaps = 0;
    const char *algo_name = "";
    const char *label = "";

    switch (field) {
        case SORT_BY_TITLE:
            sort_bubble(arr, n, field, &comps, &swaps);
            algo_name = "Bubble Sort";
            label = "Title (A-Z)";
            break;
        case SORT_BY_ARTIST:
            sort_bubble(arr, n, field, &comps, &swaps);
            algo_name = "Bubble Sort";
            label = "Artist (A-Z)";
            break;
        case SORT_BY_DURATION:
            sort_insertion(arr, n, field, &comps, &swaps);
            algo_name = "Insertion Sort";
            label = "Duration (Shortest First)";
            break;
        case SORT_BY_PLAYS:
            sort_insertion(arr, n, field, &comps, &swaps);
            algo_name = "Insertion Sort";
            label = "Play Count (Most Played First)";
            break;
    }

    printf("\n  %sSorted by:%s %s  |  %sAlgorithm:%s %s\n\n",
           CLR_ACCENT, CLR_RESET, label, CLR_ACCENT, CLR_RESET, algo_name);
    print_song_table_header();
    for (int i = 0; i < n; i++) {
        int is_fav = favs ? fav_is_favourite(favs, arr[i]->id) : 0;
        print_song_row(arr[i], is_fav);
    }
    ui_print_divider('-', 79);
    printf("  Songs: %d  |  Comparisons: %d  |  Swaps/Shifts: %d\n", n, comps, swaps);
    free(arr);
}
