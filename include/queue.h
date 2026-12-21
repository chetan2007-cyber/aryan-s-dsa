#ifndef QUEUE_H
#define QUEUE_H

#include "types.h"
#include "music_library.h"

/* FIFO Queue node for upcoming playback songs */
typedef struct QueueNode {
    int song_id;
    struct QueueNode *next;
} QueueNode;

/* Upcoming Songs Queue */
struct SongQueue {
    QueueNode *front;
    QueueNode *rear;
    int count;
};

/* Core Queue operations */
void queue_init(SongQueue *q);
void queue_free(SongQueue *q);
int  queue_enqueue(SongQueue *q, int song_id);
int  queue_dequeue(SongQueue *q, int *out_song_id);
int  queue_peek(const SongQueue *q, int *out_song_id);
int  queue_remove_song(SongQueue *q, int song_id);
void queue_clear(SongQueue *q);
void queue_display(const SongQueue *q, const MusicLibrary *lib, const HashTable *ht);

#endif /* QUEUE_H */
