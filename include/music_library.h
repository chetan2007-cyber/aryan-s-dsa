#ifndef MUSIC_LIBRARY_H
#define MUSIC_LIBRARY_H

#include "types.h"
#include "hash_table.h"

/* Singly Linked List node for the main Music Library */
struct SongNode {
    Song data;
    struct SongNode *next;
};

/* Singly Linked List container */
struct MusicLibrary {
    SongNode *head;
    SongNode *tail;
    int count;
    int next_id;
};

/* Lifecycle */
void      library_init(MusicLibrary *lib);
void      library_free(MusicLibrary *lib, HashTable *ht);

/* Core Singly Linked List operations (kept synchronized with Hash Table) */
SongNode *library_insert_song(MusicLibrary *lib, HashTable *ht, const Song *song, int auto_id);
int       library_delete_song(MusicLibrary *lib, HashTable *ht, int song_id, Song *deleted_out);
SongNode *library_find_by_id(const MusicLibrary *lib, const HashTable *ht, int song_id);
SongNode *library_find_linear_by_id(const MusicLibrary *lib, int song_id);
int       library_is_duplicate(const MusicLibrary *lib, const char *title, const char *artist, int ignore_id);
int       library_update_song(MusicLibrary *lib, const HashTable *ht, int song_id,
                              const char *title, const char *artist, const char *album,
                              const char *genre, int min, int sec);
int       library_total_duration_sec(const MusicLibrary *lib);
int       library_validate_song(const Song *song);
void      library_load_sample_data(MusicLibrary *lib, HashTable *ht);

/* Display helper */
void      library_display_all(const MusicLibrary *lib, const FavouritesList *favs);

#endif /* MUSIC_LIBRARY_H */
