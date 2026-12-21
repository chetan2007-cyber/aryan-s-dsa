#ifndef HISTORY_H
#define HISTORY_H

#include "types.h"
#include "music_library.h"

/* Stack node for Recently Played songs (LIFO) */
typedef struct HistoryNode {
    int song_id;
    char timestamp[MAX_TIME_LEN];
    struct HistoryNode *next;
} HistoryNode;

/* Recently Played Stack */
struct HistoryStack {
    HistoryNode *top;
    int count;
    int capacity;
};

/* Stack node for Undo Delete functionality (LIFO) */
typedef struct UndoNode {
    Song song;
    struct UndoNode *next;
} UndoNode;

/* Undo Deleted Songs Stack */
struct UndoStack {
    UndoNode *top;
    int count;
};

/* Recently Played History Stack operations */
void history_init(HistoryStack *hs, int capacity);
void history_free(HistoryStack *hs);
int  history_push(HistoryStack *hs, int song_id, const char *timestamp);
int  history_pop(HistoryStack *hs, int *out_song_id, char *out_timestamp, size_t ts_size);
int  history_peek(const HistoryStack *hs, int *out_song_id, char *out_timestamp, size_t ts_size);
void history_clear(HistoryStack *hs);
void history_remove_song(HistoryStack *hs, int song_id);
void history_display(const HistoryStack *hs, const MusicLibrary *lib, const HashTable *ht);
void history_display_most_played(const MusicLibrary *lib, const FavouritesList *favs, int top_n);

/* Undo Stack operations for restoring deleted songs */
void undo_init(UndoStack *us);
void undo_free(UndoStack *us);
int  undo_push(UndoStack *us, const Song *song);
int  undo_pop(UndoStack *us, Song *out_song);
int  undo_peek(const UndoStack *us, Song *out_song);
void undo_clear(UndoStack *us);

#endif /* HISTORY_H */
