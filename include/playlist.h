#ifndef PLAYLIST_H
#define PLAYLIST_H

#include "types.h"
#include "music_library.h"

/* Doubly Linked List node inside a Playlist */
typedef struct PlaylistSongNode {
    int song_id;
    struct PlaylistSongNode *prev;
    struct PlaylistSongNode *next;
} PlaylistSongNode;

/* Single Playlist containing a Doubly Linked List of songs */
typedef struct Playlist {
    int id;
    char name[MAX_NAME_LEN];
    PlaylistSongNode *head;
    PlaylistSongNode *tail;
    int count;
    struct Playlist *next;    /* Linked list of playlists */
} Playlist;

/* Manager for multiple playlists */
struct PlaylistManager {
    Playlist *head;
    int count;
    int next_id;
};

/* Lifecycle */
void              pm_init(PlaylistManager *pm);
void              pm_free(PlaylistManager *pm);

/* Playlist CRUD */
Playlist         *pm_create_playlist(PlaylistManager *pm, const char *name, int explicit_id);
int               pm_delete_playlist(PlaylistManager *pm, int playlist_id);
int               pm_rename_playlist(PlaylistManager *pm, int playlist_id, const char *new_name);
Playlist         *pm_find_by_id(const PlaylistManager *pm, int playlist_id);
Playlist         *pm_find_by_name(const PlaylistManager *pm, const char *name);
void              pm_display_all(const PlaylistManager *pm, const MusicLibrary *lib, const HashTable *ht);

/* Doubly Linked List song operations within a playlist */
int               playlist_contains_song(const Playlist *pl, int song_id);
int               playlist_add_song(Playlist *pl, int song_id);
int               playlist_remove_song(Playlist *pl, int song_id);
PlaylistSongNode *playlist_find_song_node(const Playlist *pl, int song_id);
int               playlist_total_duration_sec(const Playlist *pl, const MusicLibrary *lib, const HashTable *ht);
void              playlist_display_songs(const Playlist *pl, const MusicLibrary *lib,
                                         const HashTable *ht, const FavouritesList *favs);

/* Cascade removal when a song is deleted from the main library */
void              pm_remove_song_from_all(PlaylistManager *pm, int song_id);

#endif /* PLAYLIST_H */
