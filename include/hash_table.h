#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include "types.h"

/* Forward declaration of SongNode from Singly Linked List */
typedef struct SongNode SongNode;

/* Chaining node for Hash Table collision resolution */
typedef struct HashNode {
    int song_id;
    SongNode *song_ref;       /* Points directly to the node in MusicLibrary */
    struct HashNode *next;
} HashNode;

/* Hash Table indexed by unique Song ID */
struct HashTable {
    HashNode *buckets[HASH_TABLE_SIZE];
    int count;
    int collision_inserts;    /* Tracks how many inserts hit an occupied bucket */
};

/* Core Hash Table operations */
void          hash_init(HashTable *ht);
void          hash_free(HashTable *ht);
unsigned int  hash_function(int song_id);
int           hash_insert(HashTable *ht, int song_id, SongNode *song_ref);
SongNode     *hash_search(const HashTable *ht, int song_id, int *out_bucket, int *out_probes);
int           hash_delete(HashTable *ht, int song_id);
void          hash_stats(const HashTable *ht, int *used_buckets, int *max_chain, int *collisions);
void          hash_display_buckets(const HashTable *ht);

#endif /* HASH_TABLE_H */
