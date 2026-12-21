#ifndef SEARCH_SORT_H
#define SEARCH_SORT_H

#include "types.h"
#include "music_library.h"

/* Search fields */
typedef enum {
    SEARCH_BY_TITLE  = 1,
    SEARCH_BY_ARTIST = 2,
    SEARCH_BY_ALBUM  = 3,
    SEARCH_BY_GENRE  = 4
} SearchField;

/* Sort attributes */
typedef enum {
    SORT_BY_TITLE    = 1,  /* Bubble Sort (ascending A-Z) */
    SORT_BY_ARTIST   = 2,  /* Bubble Sort (ascending A-Z) */
    SORT_BY_DURATION = 3,  /* Insertion Sort (ascending shortest-first) */
    SORT_BY_PLAYS    = 4   /* Insertion Sort (descending most-played-first) */
} SortField;

/* Linear search returning number of matched songs */
int  search_linear(const MusicLibrary *lib, const FavouritesList *favs,
                   SearchField field, const char *query, int print_results);

/* Hash-based search by Song ID */
SongNode *search_by_id_hash(const HashTable *ht, int song_id,
                            int *out_bucket, int *out_probes);

/* Build dynamic array of Song pointers from Singly Linked List */
Song **collect_song_array(const MusicLibrary *lib, int *out_count);

/* Sorting algorithms (return comparisons & swaps via out params when non-NULL) */
void sort_bubble(Song **arr, int n, SortField field, int *out_comps, int *out_swaps);
void sort_insertion(Song **arr, int n, SortField field, int *out_comps, int *out_swaps);

/* Display sorted snapshot without altering library order */
void display_sorted_songs(const MusicLibrary *lib, const FavouritesList *favs,
                          SortField field);

#endif /* SEARCH_SORT_H */
