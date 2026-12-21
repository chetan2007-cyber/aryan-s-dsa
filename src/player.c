#include "player.h"
#include "utils.h"
#include <time.h>

static int g_rng_seeded = 0;

/* ---------------- Circular Linked List Helpers ---------------- */

static void circular_free(CircularList *ring) {
    if (!ring || !ring->head) {
        if (ring) {
            ring->head = NULL;
            ring->tail = NULL;
            ring->count = 0;
        }
        return;
    }
    CircularNode *curr = ring->head;
    for (int i = 0; i < ring->count && curr; i++) {
        CircularNode *next = curr->next;
        free(curr);
        curr = next;
    }
    ring->head = NULL;
    ring->tail = NULL;
    ring->count = 0;
}

static int circular_append(CircularList *ring, int song_id) {
    if (!ring) return 0;
    CircularNode *node = (CircularNode *)malloc(sizeof(CircularNode));
    if (!node) return 0;
    node->song_id = song_id;

    if (!ring->head) {
        ring->head = node;
        ring->tail = node;
        node->next = node;    /* Points to itself for 1-node circular list */
    } else {
        node->next = ring->head;
        ring->tail->next = node;
        ring->tail = node;
    }
    ring->count++;
    return 1;
}

static CircularNode *circular_find(const CircularList *ring, int song_id) {
    if (!ring || !ring->head) return NULL;
    CircularNode *curr = ring->head;
    for (int i = 0; i < ring->count; i++) {
        if (curr->song_id == song_id) return curr;
        curr = curr->next;
    }
    return NULL;
}

/* Predecessor node in a singly circular list (used when library mode presses Prev) */
static CircularNode *circular_find_prev(const CircularList *ring, const CircularNode *target) {
    if (!ring || !ring->head || !target) return NULL;
    CircularNode *curr = ring->head;
    for (int i = 0; i < ring->count; i++) {
        if (curr->next == target) return curr;
        curr = curr->next;
    }
    return NULL;
}

/* ---------------- Shuffle Order Helper (Fisher-Yates) ---------------- */

static void rebuild_shuffle_order(MusicPlayer *player) {
    free(player->shuffle_order);
    player->shuffle_order = NULL;
    player->shuffle_len = 0;
    player->shuffle_pos = -1;

    int n = player->ring.count;
    if (n <= 0 || !player->ring.head) return;

    int *order = (int *)malloc((size_t)n * sizeof(int));
    if (!order) return;

    CircularNode *curr = player->ring.head;
    for (int i = 0; i < n; i++) {
        order[i] = curr->song_id;
        curr = curr->next;
    }

    if (!g_rng_seeded) {
        srand((unsigned int)time(NULL));
        g_rng_seeded = 1;
    }

    /* Fisher-Yates shuffle: O(n) */
    for (int i = n - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int tmp = order[i];
        order[i] = order[j];
        order[j] = tmp;
    }

    /* Keep currently playing song at position 0 if present */
    if (player->current_song_id > 0) {
        for (int i = 0; i < n; i++) {
            if (order[i] == player->current_song_id) {
                int tmp = order[0];
                order[0] = order[i];
                order[i] = tmp;
                player->shuffle_pos = 0;
                break;
            }
        }
    }

    player->shuffle_order = order;
    player->shuffle_len = n;
}

/* Record play event: increment play_count & push to Recently Played Stack */
static void record_playback(MusicPlayer *player, int song_id,
                            MusicLibrary *lib, const HashTable *ht,
                            HistoryStack *history) {
    player->current_song_id = song_id;
    player->status = PLAYER_PLAYING;

    SongNode *sn = library_find_by_id(lib, ht, song_id);
    if (sn) {
        sn->data.play_count++;
    }
    if (history) {
        history_push(history, song_id, NULL);
    }
}

/* Sync pointers (CircularNode & Doubly Linked List cursor) to current_song_id */
static void sync_cursors(MusicPlayer *player, const PlaylistManager *pm) {
    player->current_node = circular_find(&player->ring, player->current_song_id);
    player->dll_cursor = NULL;
    if (player->current_playlist_id > 0 && pm) {
        Playlist *pl = pm_find_by_id(pm, player->current_playlist_id);
        if (pl) {
            player->dll_cursor = playlist_find_song_node(pl, player->current_song_id);
        }
    }
}

/* ---------------- Public Player API ---------------- */

void player_init(MusicPlayer *player) {
    if (!player) return;
    player->current_song_id = 0;
    player->current_playlist_id = 0; /* 0 = Entire Library */
    player->status = PLAYER_STOPPED;
    player->repeat_mode = REPEAT_OFF;
    player->shuffle_enabled = 0;
    player->ring.head = NULL;
    player->ring.tail = NULL;
    player->ring.count = 0;
    player->current_node = NULL;
    player->dll_cursor = NULL;
    player->shuffle_order = NULL;
    player->shuffle_len = 0;
    player->shuffle_pos = -1;
}

void player_free(MusicPlayer *player) {
    if (!player) return;
    circular_free(&player->ring);
    free(player->shuffle_order);
    player->shuffle_order = NULL;
    player->shuffle_len = 0;
    player->shuffle_pos = -1;
    player->current_node = NULL;
    player->dll_cursor = NULL;
}

/* Rebuild the Circular Linked List from the active playlist or entire library */
int player_sync_source(MusicPlayer *player, const MusicLibrary *lib,
                       const PlaylistManager *pm) {
    if (!player) return 0;
    circular_free(&player->ring);

    if (player->current_playlist_id > 0 && pm) {
        Playlist *pl = pm_find_by_id(pm, player->current_playlist_id);
        if (!pl) {
            player->current_playlist_id = 0;
        } else {
            PlaylistSongNode *curr = pl->head;
            while (curr) {
                circular_append(&player->ring, curr->song_id);
                curr = curr->next;
            }
            sync_cursors(player, pm);
            if (player->shuffle_enabled) rebuild_shuffle_order(player);
            return player->ring.count;
        }
    }

    /* Default source: Entire Music Library */
    if (lib) {
        SongNode *curr = lib->head;
        while (curr) {
            circular_append(&player->ring, curr->data.id);
            curr = curr->next;
        }
    }
    sync_cursors(player, pm);
    if (player->shuffle_enabled) rebuild_shuffle_order(player);
    return player->ring.count;
}

int player_set_playlist(MusicPlayer *player, int playlist_id,
                        const MusicLibrary *lib, const PlaylistManager *pm) {
    if (!player) return 0;
    if (playlist_id > 0) {
        Playlist *pl = pm ? pm_find_by_id(pm, playlist_id) : NULL;
        if (!pl) return 0;
    }
    player->current_playlist_id = playlist_id;
    player->current_song_id = 0;
    player->status = PLAYER_STOPPED;
    player_sync_source(player, lib, pm);
    if (player->ring.head) {
        player->current_song_id = player->ring.head->song_id;
        sync_cursors(player, pm);
    }
    return 1;
}

int player_play_song(MusicPlayer *player, int song_id,
                     MusicLibrary *lib, const HashTable *ht,
                     const PlaylistManager *pm, HistoryStack *history) {
    if (!player || !lib) return 0;
    SongNode *sn = library_find_by_id(lib, ht, song_id);
    if (!sn) return 0;

    player_sync_source(player, lib, pm);
    if (!circular_find(&player->ring, song_id)) {
        /* If selected song isn't in the active playlist, switch to Entire Library */
        player->current_playlist_id = 0;
        player_sync_source(player, lib, pm);
    }

    record_playback(player, song_id, lib, ht, history);
    sync_cursors(player, pm);
    if (player->shuffle_enabled) {
        rebuild_shuffle_order(player);
    }
    return 1;
}

/* Advance to next song.
   Priority:
   1. Repeat One (replays current song).
   2. Upcoming Songs Queue (FIFO dequeue).
   3. Shuffle order (Fisher-Yates array).
   4. Doubly Linked List forward link (playlist) / Circular Linked List wrap-around. */
int player_next(MusicPlayer *player, MusicLibrary *lib, const HashTable *ht,
                const PlaylistManager *pm, HistoryStack *history, SongQueue *queue) {
    if (!player || !lib) return 0;

    /* 1. Repeat current song */
    if (player->repeat_mode == REPEAT_ONE && player->current_song_id > 0 &&
        library_find_by_id(lib, ht, player->current_song_id)) {
        record_playback(player, player->current_song_id, lib, ht, history);
        return 1;
    }

    /* 2. Upcoming Queue (FIFO) takes priority before playlist progression */
    if (queue && queue->count > 0) {
        int qid = 0;
        while (queue_dequeue(queue, &qid)) {
            if (library_find_by_id(lib, ht, qid)) {
                record_playback(player, qid, lib, ht, history);
                sync_cursors(player, pm);
                return 1;
            }
        }
    }

    player_sync_source(player, lib, pm);
    if (player->ring.count == 0) {
        player->status = PLAYER_STOPPED;
        player->current_song_id = 0;
        return 0;
    }

    int next_id = 0;

    /* 3. Shuffle mode */
    if (player->shuffle_enabled) {
        if (!player->shuffle_order || player->shuffle_len != player->ring.count) {
            rebuild_shuffle_order(player);
        }
        if (player->shuffle_len > 0) {
            int next_pos = player->shuffle_pos + 1;
            if (next_pos >= player->shuffle_len) {
                if (player->repeat_mode == REPEAT_ALL) {
                    int prev_id = player->current_song_id;
                    rebuild_shuffle_order(player);
                    /* Avoid playing same track twice in a row when count >= 2 */
                    if (player->shuffle_len >= 2 && player->shuffle_order[0] == prev_id) {
                        int tmp = player->shuffle_order[0];
                        player->shuffle_order[0] = player->shuffle_order[1];
                        player->shuffle_order[1] = tmp;
                    }
                    player->shuffle_pos = 0;
                    next_id = player->shuffle_order[0];
                } else {
                    player->status = PLAYER_STOPPED;
                    return -1; /* Reached end of shuffled playback */
                }
            } else {
                player->shuffle_pos = next_pos;
                next_id = player->shuffle_order[next_pos];
            }
        }
    } else if (player->current_playlist_id > 0 && player->dll_cursor) {
        /* 4a. Playlist Doubly Linked List forward traversal + Circular wrap */
        if (player->dll_cursor->next) {
            next_id = player->dll_cursor->next->song_id;
        } else if (player->repeat_mode == REPEAT_ALL) {
            next_id = player->ring.head->song_id; /* Wrap via Circular Linked List */
        } else {
            player->status = PLAYER_STOPPED;
            return -1; /* Reached end of playlist */
        }
    } else if (player->current_node) {
        /* 4b. Circular Linked List traversal */
        if (player->current_node == player->ring.tail && player->repeat_mode == REPEAT_OFF) {
            player->status = PLAYER_STOPPED;
            return -1; /* End of library */
        }
        next_id = player->current_node->next->song_id;
    } else {
        next_id = player->ring.head->song_id;
    }

    if (next_id <= 0 || !library_find_by_id(lib, ht, next_id)) {
        return 0;
    }

    record_playback(player, next_id, lib, ht, history);
    sync_cursors(player, pm);
    return 1;
}

/* Move to previous song using Doubly Linked List prev link (playlist) or Circular ring */
int player_prev(MusicPlayer *player, MusicLibrary *lib, const HashTable *ht,
                const PlaylistManager *pm, HistoryStack *history) {
    if (!player || !lib) return 0;

    if (player->repeat_mode == REPEAT_ONE && player->current_song_id > 0 &&
        library_find_by_id(lib, ht, player->current_song_id)) {
        record_playback(player, player->current_song_id, lib, ht, history);
        return 1;
    }

    player_sync_source(player, lib, pm);
    if (player->ring.count == 0) {
        player->status = PLAYER_STOPPED;
        player->current_song_id = 0;
        return 0;
    }

    int prev_id = 0;

    if (player->shuffle_enabled && player->shuffle_order && player->shuffle_len > 0) {
        int prev_pos = player->shuffle_pos - 1;
        if (prev_pos < 0) {
            if (player->repeat_mode == REPEAT_ALL) {
                prev_pos = player->shuffle_len - 1;
            } else {
                prev_pos = 0;
            }
        }
        player->shuffle_pos = prev_pos;
        prev_id = player->shuffle_order[prev_pos];
    } else if (player->current_playlist_id > 0 && player->dll_cursor) {
        /* Doubly Linked List backward traversal: O(1)! */
        if (player->dll_cursor->prev) {
            prev_id = player->dll_cursor->prev->song_id;
        } else if (player->repeat_mode == REPEAT_ALL) {
            prev_id = player->ring.tail->song_id; /* Wrap to tail */
        } else {
            return -1; /* Already at first song */
        }
    } else if (player->current_node) {
        if (player->current_node == player->ring.head && player->repeat_mode == REPEAT_OFF) {
            return -1; /* Already at first song */
        }
        CircularNode *pred = circular_find_prev(&player->ring, player->current_node);
        prev_id = pred ? pred->song_id : player->ring.head->song_id;
    } else {
        prev_id = player->ring.head->song_id;
    }

    if (prev_id <= 0 || !library_find_by_id(lib, ht, prev_id)) {
        return 0;
    }

    record_playback(player, prev_id, lib, ht, history);
    sync_cursors(player, pm);
    return 1;
}

int player_pause(MusicPlayer *player) {
    if (!player || player->status != PLAYER_PLAYING) return 0;
    player->status = PLAYER_PAUSED;
    return 1;
}

int player_resume(MusicPlayer *player) {
    if (!player || player->status != PLAYER_PAUSED || player->current_song_id <= 0) return 0;
    player->status = PLAYER_PLAYING;
    return 1;
}

void player_stop(MusicPlayer *player) {
    if (!player) return;
    player->status = PLAYER_STOPPED;
}

void player_set_shuffle(MusicPlayer *player, int enabled,
                        const MusicLibrary *lib, const PlaylistManager *pm) {
    if (!player) return;
    player->shuffle_enabled = enabled ? 1 : 0;
    player_sync_source(player, lib, pm);
    if (player->shuffle_enabled) {
        rebuild_shuffle_order(player);
    } else {
        free(player->shuffle_order);
        player->shuffle_order = NULL;
        player->shuffle_len = 0;
        player->shuffle_pos = -1;
    }
}

void player_set_repeat(MusicPlayer *player, RepeatMode mode) {
    if (!player) return;
    player->repeat_mode = mode;
}

void player_handle_song_deleted(MusicPlayer *player, int song_id,
                                const MusicLibrary *lib, const PlaylistManager *pm) {
    if (!player) return;
    if (player->current_song_id == song_id) {
        player->current_song_id = 0;
        player->status = PLAYER_STOPPED;
    }
    player_sync_source(player, lib, pm);
}

void player_handle_playlist_deleted(MusicPlayer *player, int playlist_id,
                                    const MusicLibrary *lib, const PlaylistManager *pm) {
    if (!player) return;
    if (player->current_playlist_id == playlist_id) {
        player->current_playlist_id = 0;
        player->status = PLAYER_STOPPED;
        player->current_song_id = 0;
    }
    player_sync_source(player, lib, pm);
}

const char *player_status_text(PlaybackStatus status) {
    switch (status) {
        case PLAYER_PLAYING: return "PLAYING";
        case PLAYER_PAUSED:  return "PAUSED";
        default:             return "STOPPED";
    }
}

const char *player_repeat_text(RepeatMode mode) {
    switch (mode) {
        case REPEAT_ONE: return "Repeat One";
        case REPEAT_ALL: return "Repeat All";
        default:         return "Off";
    }
}

/* Compact minimalist Now Playing bar shown in main menu and player menu */
void player_display_status_bar(const MusicPlayer *player, const MusicLibrary *lib,
                               const HashTable *ht, const PlaylistManager *pm) {
    if (!player) return;
    const char *src_name = "Entire Library";
    if (player->current_playlist_id > 0 && pm) {
        Playlist *pl = pm_find_by_id(pm, player->current_playlist_id);
        if (pl) src_name = pl->name;
    }

    SongNode *sn = (player->current_song_id > 0)
                   ? library_find_by_id(lib, ht, player->current_song_id)
                   : NULL;

    ui_print_divider('-', 60);
    if (sn) {
        printf("  %s[%s]%s %s%s%s - %s (%02d:%02d)\n",
               CLR_ACCENT, player_status_text(player->status), CLR_RESET,
               CLR_BOLD, sn->data.title, CLR_RESET,
               sn->data.artist,
               sn->data.duration_min, sn->data.duration_sec);
    } else {
        printf("  %s[%s]%s No track selected\n",
               CLR_DIM, player_status_text(player->status), CLR_RESET);
    }
    printf("  %sSource:%s %s  |  %sShuffle:%s %s  |  %sRepeat:%s %s\n",
           CLR_DIM, CLR_RESET, src_name,
           CLR_DIM, CLR_RESET, player->shuffle_enabled ? "On" : "Off",
           CLR_DIM, CLR_RESET, player_repeat_text(player->repeat_mode));
    ui_print_divider('-', 60);
}

/* Print the Circular Linked List chain visually (tail wraps back to head) */
void player_display_circular_ring(const MusicPlayer *player, const MusicLibrary *lib,
                                  const HashTable *ht) {
    if (!player || player->ring.count == 0 || !player->ring.head) {
        ui_print_info("Circular playback ring is empty.");
        return;
    }
    ui_print_header("CIRCULAR PLAYBACK RING", "Circular Linked List (tail->next == head)");
    CircularNode *curr = player->ring.head;
    for (int i = 0; i < player->ring.count; i++) {
        SongNode *sn = library_find_by_id(lib, ht, curr->song_id);
        int is_curr = (curr->song_id == player->current_song_id);
        printf("  %s[%d] %s%s%s\n",
               is_curr ? CLR_ACCENT : CLR_DIM,
               curr->song_id,
               is_curr ? "* " : "  ",
               sn ? sn->data.title : "(Missing)",
               CLR_RESET);
        if (i < player->ring.count - 1) {
            printf("       |\n       v\n");
        }
        curr = curr->next;
    }
    SongNode *head_sn = library_find_by_id(lib, ht, player->ring.tail->next->song_id);
    printf("       |\n       +--> wraps back to HEAD: [%d] %s\n",
           player->ring.tail->next->song_id,
           head_sn ? head_sn->data.title : "(Missing)");
}
