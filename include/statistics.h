#ifndef STATISTICS_H
#define STATISTICS_H

#include "types.h"
#include "music_library.h"
#include "playlist.h"
#include "history.h"
#include "queue.h"
#include "favourites.h"

/* Aggregated statistics report */
typedef struct {
    int  total_songs;
    int  total_playlists;
    int  total_favourites;
    int  total_history_entries;
    int  total_queue_entries;
    int  total_library_duration_sec;
    int  total_playlists_duration_sec;
    int  most_played_id;
    int  most_played_count;
    char top_artist[MAX_ARTIST_LEN];
    int  top_artist_songs;
    int  hash_used_buckets;
    int  hash_max_chain;
    int  hash_collisions;
} LibraryStats;

/* Compute & display statistics */
void stats_compute(const MusicLibrary *lib, const HashTable *ht,
                   const PlaylistManager *pm, const FavouritesList *favs,
                   const HistoryStack *history, const SongQueue *queue,
                   LibraryStats *out_stats);

void stats_display(const MusicLibrary *lib, const HashTable *ht,
                   const PlaylistManager *pm, const FavouritesList *favs,
                   const HistoryStack *history, const SongQueue *queue);

#endif /* STATISTICS_H */
