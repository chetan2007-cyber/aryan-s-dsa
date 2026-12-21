#ifndef FAVOURITES_H
#define FAVOURITES_H

#include "types.h"
#include "music_library.h"

/* Singly Linked List node for favourite Song IDs */
typedef struct FavNode {
    int song_id;
    struct FavNode *next;
} FavNode;

/* Favourites container */
struct FavouritesList {
    FavNode *head;
    int count;
};

/* Core operations */
void fav_init(FavouritesList *favs);
void fav_free(FavouritesList *favs);
int  fav_is_favourite(const FavouritesList *favs, int song_id);
int  fav_add(FavouritesList *favs, int song_id);
int  fav_remove(FavouritesList *favs, int song_id);
void fav_display_all(const FavouritesList *favs, const MusicLibrary *lib, const HashTable *ht);

#endif /* FAVOURITES_H */
