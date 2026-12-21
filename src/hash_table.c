#include "hash_table.h"
#include "music_library.h"
#include "utils.h"

/* Initialize empty Hash Table buckets */
void hash_init(HashTable *ht) {
    if (!ht) return;
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        ht->buckets[i] = NULL;
    }
    ht->count = 0;
    ht->collision_inserts = 0;
}

/* Free all dynamically allocated chain nodes (does NOT free SongNodes) */
void hash_free(HashTable *ht) {
    if (!ht) return;
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        HashNode *curr = ht->buckets[i];
        while (curr) {
            HashNode *next = curr->next;
            free(curr);
            curr = next;
        }
        ht->buckets[i] = NULL;
    }
    ht->count = 0;
    ht->collision_inserts = 0;
}

/* Division-method hash function: h(k) = |k| mod M
   Prime M (HASH_TABLE_SIZE = 31) reduces clustering. */
unsigned int hash_function(int song_id) {
    unsigned int key = (song_id < 0) ? (unsigned int)(-(long)song_id) : (unsigned int)song_id;
    return key % HASH_TABLE_SIZE;
}

/* Insert (song_id -> SongNode*) into Hash Table using separate chaining.
   Time Complexity: O(1) average, O(k) if updating existing ID in a chain. */
int hash_insert(HashTable *ht, int song_id, SongNode *song_ref) {
    if (!ht || !song_ref) return 0;

    unsigned int idx = hash_function(song_id);
    HashNode *curr = ht->buckets[idx];

    /* Check if key already exists; update reference if so */
    while (curr) {
        if (curr->song_id == song_id) {
            curr->song_ref = song_ref;
            return 1;
        }
        curr = curr->next;
    }

    HashNode *node = (HashNode *)malloc(sizeof(HashNode));
    if (!node) {
        return 0;
    }
    node->song_id = song_id;
    node->song_ref = song_ref;

    /* Detect collision when bucket already contains at least one entry */
    if (ht->buckets[idx] != NULL) {
        ht->collision_inserts++;
    }

    /* Insert at head of chain (O(1)) */
    node->next = ht->buckets[idx];
    ht->buckets[idx] = node;
    ht->count++;
    return 1;
}

/* Search by Song ID using hash bucket + chain traversal.
   Optional out_bucket and out_probes let users inspect hash behavior in viva demos.
   Time Complexity: O(1) average, O(n) worst case. */
SongNode *hash_search(const HashTable *ht, int song_id, int *out_bucket, int *out_probes) {
    if (!ht) return NULL;
    unsigned int idx = hash_function(song_id);
    if (out_bucket) *out_bucket = (int)idx;

    int probes = 0;
    HashNode *curr = ht->buckets[idx];
    while (curr) {
        probes++;
        if (curr->song_id == song_id) {
            if (out_probes) *out_probes = probes;
            return curr->song_ref;
        }
        curr = curr->next;
    }
    if (out_probes) *out_probes = probes;
    return NULL;
}

/* Delete a key from its hash bucket chain.
   Time Complexity: O(1) average, O(n) worst case. */
int hash_delete(HashTable *ht, int song_id) {
    if (!ht) return 0;
    unsigned int idx = hash_function(song_id);
    HashNode *curr = ht->buckets[idx];
    HashNode *prev = NULL;

    while (curr) {
        if (curr->song_id == song_id) {
            if (prev) {
                prev->next = curr->next;
            } else {
                ht->buckets[idx] = curr->next;
            }
            free(curr);
            ht->count--;
            return 1;
        }
        prev = curr;
        curr = curr->next;
    }
    return 0;
}

/* Gather occupancy, longest chain, and cumulative collision inserts */
void hash_stats(const HashTable *ht, int *used_buckets, int *max_chain, int *collisions) {
    int used = 0;
    int max_len = 0;
    if (ht) {
        for (int i = 0; i < HASH_TABLE_SIZE; i++) {
            int len = 0;
            HashNode *curr = ht->buckets[i];
            while (curr) {
                len++;
                curr = curr->next;
            }
            if (len > 0) used++;
            if (len > max_len) max_len = len;
        }
    }
    if (used_buckets) *used_buckets = used;
    if (max_chain)    *max_chain = max_len;
    if (collisions)   *collisions = ht ? ht->collision_inserts : 0;
}

/* Print non-empty hash buckets so chaining collisions are clearly visible */
void hash_display_buckets(const HashTable *ht) {
    if (!ht) return;
    ui_print_header("HASH TABLE BUCKETS", "Separate Chaining (M = 31, h(id) = id % 31)");
    int used = 0, max_chain = 0, collisions = 0;
    hash_stats(ht, &used, &max_chain, &collisions);

    printf("  Total entries : %d  |  Used buckets : %d/%d  |  Max chain : %d  |  Collisions : %d\n\n",
           ht->count, used, HASH_TABLE_SIZE, max_chain, collisions);

    if (ht->count == 0) {
        ui_print_info("Hash table is currently empty.");
        return;
    }

    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        HashNode *curr = ht->buckets[i];
        if (!curr) continue;
        printf("  %s[%02d]%s -> ", CLR_ACCENT, i, CLR_RESET);
        while (curr) {
            printf("ID %d (%s)", curr->song_id,
                   curr->song_ref ? curr->song_ref->data.title : "?");
            if (curr->next) {
                printf(" -> ");
            }
            curr = curr->next;
        }
        printf(" -> NULL\n");
    }
}
