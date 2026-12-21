#ifndef TYPES_H
#define TYPES_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* String buffer limits */
#define MAX_TITLE_LEN    100
#define MAX_ARTIST_LEN   100
#define MAX_ALBUM_LEN    100
#define MAX_GENRE_LEN     50
#define MAX_NAME_LEN      64
#define MAX_TIME_LEN      24

/* Data structure limits */
#define HASH_TABLE_SIZE   31    /* Prime size for uniform distribution & collision demo */
#define MAX_HISTORY_SIZE 100

/* Data file paths */
#define DATA_DIR         "data"
#define SONGS_FILE       "data/songs.dat"
#define PLAYLISTS_FILE   "data/playlists.dat"
#define FAVOURITES_FILE  "data/favourites.dat"
#define HISTORY_FILE     "data/history.dat"

/* File format magic identifier & version */
#define SONGS_MAGIC      "MPMS"
#define SONGS_VERSION    1

/* Core Song record */
typedef struct {
    int  id;
    char title[MAX_TITLE_LEN];
    char artist[MAX_ARTIST_LEN];
    char album[MAX_ALBUM_LEN];
    char genre[MAX_GENRE_LEN];
    int  duration_min;
    int  duration_sec;   /* Valid range: 0..59 */
    int  play_count;
} Song;

/* Playback status enum */
typedef enum {
    PLAYER_STOPPED = 0,
    PLAYER_PLAYING = 1,
    PLAYER_PAUSED  = 2
} PlaybackStatus;

/* Repeat mode enum */
typedef enum {
    REPEAT_OFF = 0,
    REPEAT_ONE = 1,
    REPEAT_ALL = 2
} RepeatMode;

/* Application-wide context holding all active data structures */
typedef struct MusicLibrary    MusicLibrary;
typedef struct HashTable       HashTable;
typedef struct PlaylistManager PlaylistManager;
typedef struct MusicPlayer     MusicPlayer;
typedef struct HistoryStack    HistoryStack;
typedef struct UndoStack       UndoStack;
typedef struct SongQueue       SongQueue;
typedef struct FavouritesList  FavouritesList;

#endif /* TYPES_H */
