#include "queue.h"
#include "utils.h"

void queue_init(SongQueue *q) {
    if (!q) return;
    q->front = NULL;
    q->rear = NULL;
    q->count = 0;
}

void queue_free(SongQueue *q) {
    queue_clear(q);
}

void queue_clear(SongQueue *q) {
    if (!q) return;
    QueueNode *curr = q->front;
    while (curr) {
        QueueNode *next = curr->next;
        free(curr);
        curr = next;
    }
    q->front = NULL;
    q->rear = NULL;
    q->count = 0;
}

/* Enqueue song at rear of FIFO Queue. Time Complexity: O(1). */
int queue_enqueue(SongQueue *q, int song_id) {
    if (!q) return 0;
    QueueNode *node = (QueueNode *)malloc(sizeof(QueueNode));
    if (!node) return 0;

    node->song_id = song_id;
    node->next = NULL;

    if (!q->rear) {
        q->front = node;
        q->rear = node;
    } else {
        q->rear->next = node;
        q->rear = node;
    }
    q->count++;
    return 1;
}

/* Dequeue song from front of FIFO Queue. Time Complexity: O(1). */
int queue_dequeue(SongQueue *q, int *out_song_id) {
    if (!q || !q->front) return 0;
    QueueNode *node = q->front;
    if (out_song_id) *out_song_id = node->song_id;
    q->front = node->next;
    if (!q->front) {
        q->rear = NULL;
    }
    free(node);
    q->count--;
    return 1;
}

int queue_peek(const SongQueue *q, int *out_song_id) {
    if (!q || !q->front) return 0;
    if (out_song_id) *out_song_id = q->front->song_id;
    return 1;
}

/* Remove all occurrences of a deleted song from the queue */
int queue_remove_song(SongQueue *q, int song_id) {
    if (!q) return 0;
    int removed = 0;
    QueueNode *curr = q->front;
    QueueNode *prev = NULL;

    while (curr) {
        if (curr->song_id == song_id) {
            QueueNode *del = curr;
            if (prev) {
                prev->next = curr->next;
            } else {
                q->front = curr->next;
            }
            if (curr == q->rear) {
                q->rear = prev;
            }
            curr = curr->next;
            free(del);
            q->count--;
            removed++;
        } else {
            prev = curr;
            curr = curr->next;
        }
    }
    return removed;
}

void queue_display(const SongQueue *q, const MusicLibrary *lib, const HashTable *ht) {
    if (!q || !q->front) {
        ui_print_info("Upcoming playback queue is empty.");
        return;
    }
    printf("\n%s%-6s %-4s %-24s %-18s %-7s%s\n",
           CLR_ACCENT, "ORDER", "ID", "TITLE", "ARTIST", "LENGTH", CLR_RESET);
    ui_print_divider('-', 64);

    QueueNode *curr = q->front;
    int pos = 1;
    while (curr) {
        SongNode *sn = library_find_by_id(lib, ht, curr->song_id);
        if (sn) {
            char dur[16];
            snprintf(dur, sizeof(dur), "%02d:%02d", sn->data.duration_min, sn->data.duration_sec);
            printf("%-6s %-4d %-24.24s %-18.18s %-7s\n",
                   (pos == 1) ? "NEXT" : (curr->next ? "WAIT" : "LAST"),
                   sn->data.id, sn->data.title, sn->data.artist, dur);
        }
        curr = curr->next;
        pos++;
    }
    ui_print_divider('-', 64);
    printf("  Total queued songs (FIFO): %d\n", q->count);
}
