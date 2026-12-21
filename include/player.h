#ifndef PLAYER_H
#define PLAYER_H

#include "types.h"
#include "music_library.h"
#include "playlist.h"
#include "history.h"
#include "queue.h"

/* Circular Linked List node for continuous playback ring */
typedef struct CircularNode {
    int song_id;
    struct CircularNode *next;
} CircularNode;

/* Circular Linked List container (tail->next == head) */
typedef struct {
    CircularNode *head;
    CircularNode *tail;
    int count;
} CircularList;

/* Simulated Music Player state */
struct MusicPlayer {
    int            current_song_id;
    int            current_playlist_id;  /* 0 = Entire Music Library */
    PlaybackStatus status;
    RepeatMode     repeat_mode;
    int            shuffle_enabled;
    CircularList   ring;                 /* Circular Linked List for wrap-around */
    CircularNode  *current_node;         /* Pointer inside Circular Linked List */
    PlaylistSongNode *dll_cursor;        /* Pointer inside Playlist Doubly Linked List */
    int           *shuffle_order;        /* Randomized track order for Shuffle */
    int            shuffle_len;
    int            shuffle_pos;
};

/* Lifecycle */
void player_init(MusicPlayer *player);
void player_free(MusicPlayer *player);

/* Rebuild playback ring & shuffle order from active source */
int  player_sync_source(MusicPlayer *player, const MusicLibrary *lib,
                        const PlaylistManager *pm);
int  player_set_playlist(MusicPlayer *player, int playlist_id,
                         const MusicLibrary *lib, const PlaylistManager *pm);

/* Playback controls */
int  player_play_song(MusicPlayer *player, int song_id,
                      MusicLibrary *lib, const HashTable *ht,
                      const PlaylistManager *pm, HistoryStack *history);
int  player_next(MusicPlayer *player, MusicLibrary *lib, const HashTable *ht,
                 const PlaylistManager *pm, HistoryStack *history, SongQueue *queue);
int  player_prev(MusicPlayer *player, MusicLibrary *lib, const HashTable *ht,
                 const PlaylistManager *pm, HistoryStack *history);
int  player_pause(MusicPlayer *player);
int  player_resume(MusicPlayer *player);
void player_stop(MusicPlayer *player);

/* Shuffle & Repeat */
void player_set_shuffle(MusicPlayer *player, int enabled,
                        const MusicLibrary *lib, const PlaylistManager *pm);
void player_set_repeat(MusicPlayer *player, RepeatMode mode);

/* Handle deleted song / playlist safely */
void player_handle_song_deleted(MusicPlayer *player, int song_id,
                                const MusicLibrary *lib, const PlaylistManager *pm);
void player_handle_playlist_deleted(MusicPlayer *player, int playlist_id,
                                    const MusicLibrary *lib, const PlaylistManager *pm);

/* Display helpers */
const char *player_status_text(PlaybackStatus status);
const char *player_repeat_text(RepeatMode mode);
void        player_display_status_bar(const MusicPlayer *player, const MusicLibrary *lib,
                                      const HashTable *ht, const PlaylistManager *pm);
void        player_display_circular_ring(const MusicPlayer *player, const MusicLibrary *lib,
                                         const HashTable *ht);

#endif /* PLAYER_H */
