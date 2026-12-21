#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

#include "types.h"
#include "music_library.h"
#include "playlist.h"
#include "favourites.h"
#include "history.h"

/* Save / Load all data files */
int file_ensure_data_dir(void);
int file_exists(const char *path);

int file_save_songs(const MusicLibrary *lib, const char *path);
int file_load_songs(MusicLibrary *lib, HashTable *ht, const char *path, int *out_loaded);

int file_save_playlists(const PlaylistManager *pm, const char *path);
int file_load_playlists(PlaylistManager *pm, const MusicLibrary *lib, const HashTable *ht,
                        const char *path, int *out_loaded);

int file_save_favourites(const FavouritesList *favs, const char *path);
int file_load_favourites(FavouritesList *favs, const MusicLibrary *lib, const HashTable *ht,
                         const char *path, int *out_loaded);

int file_save_history(const HistoryStack *history, const char *path);
int file_load_history(HistoryStack *history, const MusicLibrary *lib, const HashTable *ht,
                      const char *path, int *out_loaded);

/* High-level wrappers using default data/ paths */
int file_save_all(const MusicLibrary *lib, const PlaylistManager *pm,
                  const FavouritesList *favs, const HistoryStack *history);
int file_load_all(MusicLibrary *lib, HashTable *ht, PlaylistManager *pm,
                  FavouritesList *favs, HistoryStack *history, int *out_first_run);

#endif /* FILE_MANAGER_H */
