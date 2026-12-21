#include "file_manager.h"
#include "utils.h"
#include <errno.h>

#ifdef _WIN32
#include <direct.h>
#define MAKE_DIR(path) _mkdir(path)
#else
#include <sys/stat.h>
#define MAKE_DIR(path) mkdir(path, 0755)
#endif

/* Ensure the data/ directory exists */
int file_ensure_data_dir(void) {
    if (MAKE_DIR(DATA_DIR) == 0 || errno == EEXIST) {
        return 1;
    }
    return 0;
}

int file_exists(const char *path) {
    if (!path) return 0;
    FILE *fp = fopen(path, "rb");
    if (!fp) return 0;
    fclose(fp);
    return 1;
}

/* Safely replace target file with temp file so existing data is never corrupted */
static int replace_file_safely(const char *tmp_path, const char *target_path) {
    if (file_exists(target_path)) {
        if (remove(target_path) != 0) {
            return 0;
        }
    }
    return rename(tmp_path, target_path) == 0;
}

/* ---------------- Songs Persistence (Binary: fwrite / fread) ---------------- */

typedef struct {
    char magic[4];
    int  version;
    int  count;
    int  next_id;
} SongsFileHeader;

int file_save_songs(const MusicLibrary *lib, const char *path) {
    if (!lib || !path) return 0;
    char tmp_path[256];
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path);

    FILE *fp = fopen(tmp_path, "wb");
    if (!fp) return 0;

    SongsFileHeader hdr;
    memcpy(hdr.magic, SONGS_MAGIC, 4);
    hdr.version = SONGS_VERSION;
    hdr.count = lib->count;
    hdr.next_id = lib->next_id;

    int ok = (fwrite(&hdr, sizeof(hdr), 1, fp) == 1);
    SongNode *curr = lib->head;
    while (ok && curr) {
        if (fwrite(&curr->data, sizeof(Song), 1, fp) != 1) {
            ok = 0;
        }
        curr = curr->next;
    }

    if (fclose(fp) != 0) ok = 0;
    if (!ok) {
        remove(tmp_path);
        return 0;
    }
    return replace_file_safely(tmp_path, path);
}

int file_load_songs(MusicLibrary *lib, HashTable *ht, const char *path, int *out_loaded) {
    if (out_loaded) *out_loaded = 0;
    if (!lib || !path) return 0;

    FILE *fp = fopen(path, "rb");
    if (!fp) return -1; /* File does not exist */

    /* Check empty file gracefully */
    fseek(fp, 0, SEEK_END);
    long file_size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (file_size == 0) {
        fclose(fp);
        return 1;
    }

    SongsFileHeader hdr;
    if (fread(&hdr, sizeof(hdr), 1, fp) != 1 ||
        memcmp(hdr.magic, SONGS_MAGIC, 4) != 0 ||
        hdr.version != SONGS_VERSION ||
        hdr.count < 0 || hdr.count > 100000) {
        fclose(fp);
        return 0; /* Corrupted or incompatible file */
    }

    /* Reset current library only after header validation succeeds */
    library_free(lib, ht);

    int loaded = 0;
    for (int i = 0; i < hdr.count; i++) {
        Song s;
        if (fread(&s, sizeof(Song), 1, fp) != 1) {
            break;
        }
        /* Ensure null-termination against corrupted records */
        s.title[MAX_TITLE_LEN - 1]   = '\0';
        s.artist[MAX_ARTIST_LEN - 1] = '\0';
        s.album[MAX_ALBUM_LEN - 1]   = '\0';
        s.genre[MAX_GENRE_LEN - 1]   = '\0';
        str_trim(s.title);
        str_trim(s.artist);
        str_trim(s.album);
        str_trim(s.genre);

        if (library_validate_song(&s) && s.id > 0) {
            if (library_insert_song(lib, ht, &s, 0) != NULL) {
                loaded++;
            }
        }
    }

    if (hdr.next_id > lib->next_id) {
        lib->next_id = hdr.next_id;
    }

    fclose(fp);
    if (out_loaded) *out_loaded = loaded;
    return 1;
}

/* ---------------- Playlists Persistence (Text: fprintf / fgets) ----------------
   Format:
     PLAYLIST|<id>|<name>
     SONG|<song_id>
     END
*/

int file_save_playlists(const PlaylistManager *pm, const char *path) {
    if (!pm || !path) return 0;
    char tmp_path[256];
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path);

    FILE *fp = fopen(tmp_path, "w");
    if (!fp) return 0;

    int ok = (fprintf(fp, "PLAYLISTS_V1\n") > 0);
    Playlist *pl = pm->head;
    while (ok && pl) {
        if (fprintf(fp, "PLAYLIST|%d|%s\n", pl->id, pl->name) < 0) {
            ok = 0;
            break;
        }
        PlaylistSongNode *sn = pl->head;
        while (ok && sn) {
            if (fprintf(fp, "SONG|%d\n", sn->song_id) < 0) {
                ok = 0;
                break;
            }
            sn = sn->next;
        }
        if (ok && fprintf(fp, "END\n") < 0) ok = 0;
        pl = pl->next;
    }

    if (fclose(fp) != 0) ok = 0;
    if (!ok) {
        remove(tmp_path);
        return 0;
    }
    return replace_file_safely(tmp_path, path);
}

int file_load_playlists(PlaylistManager *pm, const MusicLibrary *lib, const HashTable *ht,
                        const char *path, int *out_loaded) {
    if (out_loaded) *out_loaded = 0;
    if (!pm || !path) return 0;

    FILE *fp = fopen(path, "r");
    if (!fp) return -1;

    char line[256];
    if (!fgets(line, sizeof(line), fp)) {
        fclose(fp);
        return 1; /* Empty file */
    }
    str_trim(line);
    if (strcmp(line, "PLAYLISTS_V1") != 0) {
        fclose(fp);
        return 0;
    }

    pm_free(pm);
    Playlist *current_pl = NULL;
    int loaded = 0;

    while (fgets(line, sizeof(line), fp)) {
        str_trim(line);
        if (strncmp(line, "PLAYLIST|", 9) == 0) {
            char *sep = strchr(line + 9, '|');
            if (!sep) continue;
            *sep = '\0';
            int id = atoi(line + 9);
            const char *name = sep + 1;
            if (id > 0 && name[0] != '\0') {
                current_pl = pm_create_playlist(pm, name, id);
                if (current_pl) loaded++;
            }
        } else if (strncmp(line, "SONG|", 5) == 0 && current_pl) {
            int sid = atoi(line + 5);
            if (sid > 0 && library_find_by_id(lib, ht, sid) != NULL) {
                playlist_add_song(current_pl, sid);
            }
        } else if (strcmp(line, "END") == 0) {
            current_pl = NULL;
        }
    }

    fclose(fp);
    if (out_loaded) *out_loaded = loaded;
    return 1;
}

/* ---------------- Favourites Persistence (Text: fprintf / fscanf) ---------------- */

int file_save_favourites(const FavouritesList *favs, const char *path) {
    if (!favs || !path) return 0;
    char tmp_path[256];
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path);

    FILE *fp = fopen(tmp_path, "w");
    if (!fp) return 0;

    int ok = (fprintf(fp, "FAVOURITES_V1\n") > 0);
    FavNode *curr = favs->head;
    while (ok && curr) {
        if (fprintf(fp, "%d\n", curr->song_id) < 0) ok = 0;
        curr = curr->next;
    }

    if (fclose(fp) != 0) ok = 0;
    if (!ok) {
        remove(tmp_path);
        return 0;
    }
    return replace_file_safely(tmp_path, path);
}

int file_load_favourites(FavouritesList *favs, const MusicLibrary *lib, const HashTable *ht,
                         const char *path, int *out_loaded) {
    if (out_loaded) *out_loaded = 0;
    if (!favs || !path) return 0;

    FILE *fp = fopen(path, "r");
    if (!fp) return -1;

    char line[64];
    if (!fgets(line, sizeof(line), fp)) {
        fclose(fp);
        return 1; /* Empty file */
    }
    str_trim(line);
    if (strcmp(line, "FAVOURITES_V1") != 0) {
        fclose(fp);
        return 0;
    }

    fav_free(favs);
    int loaded = 0;
    int sid = 0;
    while (fscanf(fp, "%d", &sid) == 1) {
        if (sid > 0 && library_find_by_id(lib, ht, sid) != NULL) {
            if (fav_add(favs, sid) == 1) loaded++;
        }
    }

    fclose(fp);
    if (out_loaded) *out_loaded = loaded;
    return 1;
}

/* ---------------- History Persistence (Text: fprintf / fgets) ----------------
   Saved top-to-bottom (most recent first) and restored in reverse so the
   LIFO Stack order stays identical across restarts. */

int file_save_history(const HistoryStack *history, const char *path) {
    if (!history || !path) return 0;
    char tmp_path[256];
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path);

    FILE *fp = fopen(tmp_path, "w");
    if (!fp) return 0;

    int ok = (fprintf(fp, "HISTORY_V1\n") > 0);
    HistoryNode *curr = history->top;
    while (ok && curr) {
        if (fprintf(fp, "%d|%s\n", curr->song_id, curr->timestamp) < 0) ok = 0;
        curr = curr->next;
    }

    if (fclose(fp) != 0) ok = 0;
    if (!ok) {
        remove(tmp_path);
        return 0;
    }
    return replace_file_safely(tmp_path, path);
}

int file_load_history(HistoryStack *history, const MusicLibrary *lib, const HashTable *ht,
                      const char *path, int *out_loaded) {
    if (out_loaded) *out_loaded = 0;
    if (!history || !path) return 0;

    FILE *fp = fopen(path, "r");
    if (!fp) return -1;

    char line[128];
    if (!fgets(line, sizeof(line), fp)) {
        fclose(fp);
        return 1; /* Empty file */
    }
    str_trim(line);
    if (strcmp(line, "HISTORY_V1") != 0) {
        fclose(fp);
        return 0;
    }

    int ids[MAX_HISTORY_SIZE];
    char timestamps[MAX_HISTORY_SIZE][MAX_TIME_LEN];
    int count = 0;

    while (fgets(line, sizeof(line), fp) && count < MAX_HISTORY_SIZE) {
        str_trim(line);
        char *sep = strchr(line, '|');
        if (!sep) continue;
        *sep = '\0';
        int sid = atoi(line);
        if (sid > 0 && library_find_by_id(lib, ht, sid) != NULL) {
            ids[count] = sid;
            str_copy_safe(timestamps[count], sep + 1, MAX_TIME_LEN);
            count++;
        }
    }
    fclose(fp);

    history_clear(history);
    /* Push from oldest to newest so newest ends up on top of the Stack */
    for (int i = count - 1; i >= 0; i--) {
        history_push(history, ids[i], timestamps[i]);
    }

    if (out_loaded) *out_loaded = count;
    return 1;
}

/* ---------------- High-level Save / Load ---------------- */

int file_save_all(const MusicLibrary *lib, const PlaylistManager *pm,
                  const FavouritesList *favs, const HistoryStack *history) {
    file_ensure_data_dir();
    int ok = 1;
    if (!file_save_songs(lib, SONGS_FILE)) ok = 0;
    if (!file_save_playlists(pm, PLAYLISTS_FILE)) ok = 0;
    if (!file_save_favourites(favs, FAVOURITES_FILE)) ok = 0;
    if (!file_save_history(history, HISTORY_FILE)) ok = 0;
    return ok;
}

int file_load_all(MusicLibrary *lib, HashTable *ht, PlaylistManager *pm,
                  FavouritesList *favs, HistoryStack *history, int *out_first_run) {
    if (out_first_run) *out_first_run = 0;
    file_ensure_data_dir();

    int songs_loaded = 0, pl_loaded = 0, fav_loaded = 0, hist_loaded = 0;
    int songs_status = file_load_songs(lib, ht, SONGS_FILE, &songs_loaded);

    if (songs_status == -1) {
        /* Genuine first launch: songs.dat does not exist yet */
        if (out_first_run) *out_first_run = 1;
        return 1;
    }

    int ok = (songs_status == 1);
    int r_pl = file_load_playlists(pm, lib, ht, PLAYLISTS_FILE, &pl_loaded);
    int r_fav = file_load_favourites(favs, lib, ht, FAVOURITES_FILE, &fav_loaded);
    int r_hist = file_load_history(history, lib, ht, HISTORY_FILE, &hist_loaded);

    if (r_pl == 0 || r_fav == 0 || r_hist == 0) {
        ok = 0;
    }
    return ok;
}
