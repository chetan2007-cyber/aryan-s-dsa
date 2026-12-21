#include "statistics.h"
#include "utils.h"

/* Temporary node for counting songs per artist */
typedef struct ArtistCount {
    char name[MAX_ARTIST_LEN];
    int count;
    struct ArtistCount *next;
} ArtistCount;

static void find_top_artist(const MusicLibrary *lib, char *out_name, size_t name_size, int *out_count) {
    if (out_name && name_size > 0) out_name[0] = '\0';
    if (out_count) *out_count = 0;
    if (!lib || !lib->head) return;

    ArtistCount *list = NULL;
    SongNode *curr = lib->head;

    while (curr) {
        ArtistCount *ac = list;
        while (ac && str_casecmp(ac->name, curr->data.artist) != 0) {
            ac = ac->next;
        }
        if (ac) {
            ac->count++;
        } else {
            ArtistCount *node = (ArtistCount *)malloc(sizeof(ArtistCount));
            if (node) {
                str_copy_safe(node->name, curr->data.artist, MAX_ARTIST_LEN);
                node->count = 1;
                node->next = list;
                list = node;
            }
        }
        curr = curr->next;
    }

    int best = 0;
    const char *best_name = "";
    ArtistCount *ac = list;
    while (ac) {
        if (ac->count > best) {
            best = ac->count;
            best_name = ac->name;
        }
        ac = ac->next;
    }
    if (out_name && name_size > 0) str_copy_safe(out_name, best_name, name_size);
    if (out_count) *out_count = best;

    while (list) {
        ArtistCount *next = list->next;
        free(list);
        list = next;
    }
}

void stats_compute(const MusicLibrary *lib, const HashTable *ht,
                   const PlaylistManager *pm, const FavouritesList *favs,
                   const HistoryStack *history, const SongQueue *queue,
                   LibraryStats *out_stats) {
    if (!out_stats) return;
    memset(out_stats, 0, sizeof(*out_stats));

    out_stats->total_songs = lib ? lib->count : 0;
    out_stats->total_playlists = pm ? pm->count : 0;
    out_stats->total_favourites = favs ? favs->count : 0;
    out_stats->total_history_entries = history ? history->count : 0;
    out_stats->total_queue_entries = queue ? queue->count : 0;
    out_stats->total_library_duration_sec = library_total_duration_sec(lib);

    /* Sum durations across all playlists */
    if (pm) {
        Playlist *pl = pm->head;
        while (pl) {
            out_stats->total_playlists_duration_sec += playlist_total_duration_sec(pl, lib, ht);
            pl = pl->next;
        }
    }

    /* Find most played song */
    if (lib) {
        SongNode *curr = lib->head;
        int best_plays = -1;
        while (curr) {
            if (curr->data.play_count > best_plays) {
                best_plays = curr->data.play_count;
                out_stats->most_played_id = curr->data.id;
                out_stats->most_played_count = curr->data.play_count;
            }
            curr = curr->next;
        }
    }

    find_top_artist(lib, out_stats->top_artist, MAX_ARTIST_LEN, &out_stats->top_artist_songs);

    if (ht) {
        hash_stats(ht, &out_stats->hash_used_buckets,
                   &out_stats->hash_max_chain,
                   &out_stats->hash_collisions);
    }
}

void stats_display(const MusicLibrary *lib, const HashTable *ht,
                   const PlaylistManager *pm, const FavouritesList *favs,
                   const HistoryStack *history, const SongQueue *queue) {
    LibraryStats st;
    stats_compute(lib, ht, pm, favs, history, queue, &st);

    char lib_dur[32], pl_dur[32];
    format_duration(st.total_library_duration_sec, lib_dur, sizeof(lib_dur));
    format_duration(st.total_playlists_duration_sec, pl_dur, sizeof(pl_dur));

    ui_print_header("PLAYLIST & LIBRARY STATISTICS", "Live overview of your music collection");

    printf("  %-30s %s%d%s\n", "Total songs in library:", CLR_ACCENT, st.total_songs, CLR_RESET);
    printf("  %-30s %s%d%s\n", "Total playlists:", CLR_ACCENT, st.total_playlists, CLR_RESET);
    printf("  %-30s %s%d%s\n", "Total favourite songs:", CLR_ACCENT, st.total_favourites, CLR_RESET);
    printf("  %-30s %s%d%s\n", "Listening history entries:", CLR_ACCENT, st.total_history_entries, CLR_RESET);
    printf("  %-30s %s%d%s\n", "Upcoming queue entries:", CLR_ACCENT, st.total_queue_entries, CLR_RESET);
    printf("  %-30s %s%s%s\n", "Total library duration:", CLR_ACCENT, lib_dur, CLR_RESET);
    printf("  %-30s %s%s%s\n", "Total playlist duration:", CLR_ACCENT, pl_dur, CLR_RESET);

    ui_print_divider('-', 60);

    SongNode *mp = (st.most_played_id > 0) ? library_find_by_id(lib, ht, st.most_played_id) : NULL;
    if (mp) {
        printf("  %-30s %s - %s (%d plays)\n",
               "Most played song:", mp->data.title, mp->data.artist, st.most_played_count);
    } else {
        printf("  %-30s N/A\n", "Most played song:");
    }

    if (st.top_artist[0] != '\0') {
        printf("  %-30s %s (%d song(s))\n",
               "Top artist (most songs):", st.top_artist, st.top_artist_songs);
    } else {
        printf("  %-30s N/A\n", "Top artist (most songs):");
    }

    ui_print_divider('-', 60);
    printf("  %sHash Table Diagnostics (Size = %d, Chaining):%s\n", CLR_DIM, HASH_TABLE_SIZE, CLR_RESET);
    printf("  Used buckets: %d/%d  |  Max chain length: %d  |  Collision inserts: %d\n",
           st.hash_used_buckets, HASH_TABLE_SIZE, st.hash_max_chain, st.hash_collisions);

    /* Per-playlist duration breakdown */
    if (pm && pm->count > 0) {
        ui_print_divider('-', 60);
        printf("  %sPlaylist Breakdown:%s\n", CLR_ACCENT, CLR_RESET);
        Playlist *pl = pm->head;
        while (pl) {
            char dur[32];
            format_duration(playlist_total_duration_sec(pl, lib, ht), dur, sizeof(dur));
            printf("    - %-26.26s  %3d song(s)  |  %s\n", pl->name, pl->count, dur);
            pl = pl->next;
        }
    }
}
