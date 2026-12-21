#include "types.h"
#include "utils.h"
#include "hash_table.h"
#include "music_library.h"
#include "playlist.h"
#include "player.h"
#include "history.h"
#include "queue.h"
#include "favourites.h"
#include "search_sort.h"
#include "statistics.h"
#include "file_manager.h"

/* Application state container */
typedef struct {
    MusicLibrary    library;
    HashTable       hash_table;
    PlaylistManager playlists;
    MusicPlayer     player;
    HistoryStack    history;
    UndoStack       undo_stack;
    SongQueue       up_next;
    FavouritesList  favourites;
    int             dirty;
} AppState;

static void auto_save(AppState *app) {
    if (file_save_all(&app->library, &app->playlists, &app->favourites, &app->history)) {
        app->dirty = 0;
    }
}

/* Populate starter playlists & favourites only on genuine first run */
static void seed_starter_collections(AppState *app) {
    library_load_sample_data(&app->library, &app->hash_table);

    Playlist *hits = pm_create_playlist(&app->playlists, "Top Hits", 0);
    if (hits) {
        playlist_add_song(hits, 2);  /* Blinding Lights */
        playlist_add_song(hits, 3);  /* Shape of You */
        playlist_add_song(hits, 4);  /* Believer */
        playlist_add_song(hits, 8);  /* Heat Waves */
        playlist_add_song(hits, 10); /* Faded */
    }

    Playlist *chill = pm_create_playlist(&app->playlists, "Chill Vibes", 0);
    if (chill) {
        playlist_add_song(chill, 1);  /* Perfect */
        playlist_add_song(chill, 6);  /* Night Changes */
        playlist_add_song(chill, 9);  /* Let Her Go */
        playlist_add_song(chill, 12); /* Yellow */
    }

    fav_add(&app->favourites, 1);
    fav_add(&app->favourites, 2);
    fav_add(&app->favourites, 8);

    history_push(&app->history, 9, NULL);
    history_push(&app->history, 1, NULL);
    history_push(&app->history, 2, NULL);

    queue_enqueue(&app->up_next, 3);
    queue_enqueue(&app->up_next, 10);

    player_sync_source(&app->player, &app->library, &app->playlists);
    auto_save(app);
}

static void show_welcome_screen(int first_run) {
    ui_clear_screen();
    printf("\n");
    ui_print_divider('=', 48);
    printf("%s%s          MUSIC PLAYLIST MANAGER%s\n", CLR_BOLD, CLR_ACCENT, CLR_RESET);
    printf("%s         Your Personal Music Library%s\n", CLR_DIM, CLR_RESET);
    ui_print_divider('=', 48);
    printf("\n  %sDSA Mini Project in C%s\n", CLR_TEXT, CLR_RESET);
    printf("  %sSingly/Doubly/Circular Lists | Stack | Queue | Hash Table%s\n", CLR_DIM, CLR_RESET);
    if (first_run) {
        ui_print_success("First launch detected: loaded 12 sample songs and 2 starter playlists.");
    } else {
        ui_print_info("Saved library data loaded successfully.");
    }
    ui_pause();
}

/* ---------------- Helper Actions ---------------- */

static void action_add_song(AppState *app) {
    Song s;
    memset(&s, 0, sizeof(s));
    ui_print_header("ADD NEW SONG", "Insert into Singly Linked List & Hash Table");

    if (!input_read_nonempty("  Song title  : ", s.title, MAX_TITLE_LEN)) return;
    if (!input_read_nonempty("  Artist name : ", s.artist, MAX_ARTIST_LEN)) return;

    if (library_is_duplicate(&app->library, s.title, s.artist, 0)) {
        ui_print_warning("A song with the same title and artist already exists.");
        if (!input_confirm("  Do you still want to add it?")) {
            ui_print_info("Operation cancelled.");
            return;
        }
    }

    if (!input_read_nonempty("  Album name  : ", s.album, MAX_ALBUM_LEN)) return;
    if (!input_read_nonempty("  Genre       : ", s.genre, MAX_GENRE_LEN)) return;

    while (1) {
        if (!input_read_int("  Duration (minutes, 0-300): ", 0, 300, &s.duration_min)) return;
        if (!input_read_int("  Duration (seconds, 0-59) : ", 0, 59, &s.duration_sec)) return;
        if (s.duration_min == 0 && s.duration_sec == 0) {
            ui_print_warning("Duration must be greater than 00:00.");
            continue;
        }
        break;
    }

    SongNode *node = library_insert_song(&app->library, &app->hash_table, &s, 1);
    if (!node) {
        ui_print_error("Failed to add song (memory allocation or validation error).");
        return;
    }

    player_sync_source(&app->player, &app->library, &app->playlists);
    auto_save(app);

    char msg[256];
    snprintf(msg, sizeof(msg), "Added \"%s\" (ID %d, hash bucket %u).",
             node->data.title, node->data.id, hash_function(node->data.id));
    ui_print_success(msg);
}

static void action_delete_song(AppState *app) {
    if (app->library.count == 0) {
        ui_print_info("Music library is empty.");
        return;
    }
    library_display_all(&app->library, &app->favourites);
    int id = 0;
    if (!input_read_int("\n  Enter Song ID to delete (0 to cancel): ", 0, 999999, &id) || id == 0) {
        return;
    }
    SongNode *sn = library_find_by_id(&app->library, &app->hash_table, id);
    if (!sn) {
        ui_print_error("Song ID not found.");
        return;
    }
    print_song_detail(&sn->data, fav_is_favourite(&app->favourites, id));
    if (!input_confirm("  Permanently delete this song from library and playlists?")) {
        ui_print_info("Deletion cancelled.");
        return;
    }

    Song deleted;
    if (library_delete_song(&app->library, &app->hash_table, id, &deleted)) {
        undo_push(&app->undo_stack, &deleted);
        pm_remove_song_from_all(&app->playlists, id);
        fav_remove(&app->favourites, id);
        queue_remove_song(&app->up_next, id);
        history_remove_song(&app->history, id);
        player_handle_song_deleted(&app->player, id, &app->library, &app->playlists);
        auto_save(app);
        ui_print_success("Song deleted. You can undo this deletion from the Music Library menu.");
    } else {
        ui_print_error("Failed to delete song.");
    }
}

static void action_undo_delete(AppState *app) {
    Song restored;
    if (!undo_peek(&app->undo_stack, &restored)) {
        ui_print_info("No deleted songs available to undo.");
        return;
    }
    printf("\n  Last deleted song: %s - %s (ID %d)\n",
           restored.title, restored.artist, restored.id);
    if (!input_confirm("  Restore this song to the library?")) {
        return;
    }
    undo_pop(&app->undo_stack, &restored);
    int keep_id = (library_find_by_id(&app->library, &app->hash_table, restored.id) == NULL);
    SongNode *sn = library_insert_song(&app->library, &app->hash_table, &restored, !keep_id);
    if (sn) {
        player_sync_source(&app->player, &app->library, &app->playlists);
        auto_save(app);
        char msg[256];
        snprintf(msg, sizeof(msg), "Restored \"%s\" (ID %d) from Undo Stack.", sn->data.title, sn->data.id);
        ui_print_success(msg);
    } else {
        ui_print_error("Could not restore song.");
    }
}

static void action_update_song(AppState *app) {
    if (app->library.count == 0) {
        ui_print_info("Music library is empty.");
        return;
    }
    library_display_all(&app->library, &app->favourites);
    int id = 0;
    if (!input_read_int("\n  Enter Song ID to update (0 to cancel): ", 0, 999999, &id) || id == 0) {
        return;
    }
    SongNode *sn = library_find_by_id(&app->library, &app->hash_table, id);
    if (!sn) {
        ui_print_error("Song ID not found.");
        return;
    }
    print_song_detail(&sn->data, fav_is_favourite(&app->favourites, id));
    ui_print_info("Leave a field blank to keep its current value.");

    char title[MAX_TITLE_LEN], artist[MAX_ARTIST_LEN];
    char album[MAX_ALBUM_LEN], genre[MAX_GENRE_LEN];
    if (!input_read_line("  New title  : ", title, sizeof(title))) return;
    if (!input_read_line("  New artist : ", artist, sizeof(artist))) return;
    if (!input_read_line("  New album  : ", album, sizeof(album))) return;
    if (!input_read_line("  New genre  : ", genre, sizeof(genre))) return;

    const char *check_title  = title[0]  ? title  : sn->data.title;
    const char *check_artist = artist[0] ? artist : sn->data.artist;
    if (library_is_duplicate(&app->library, check_title, check_artist, id)) {
        ui_print_warning("Another song already has that title and artist.");
        if (!input_confirm("  Proceed with update anyway?")) return;
    }

    int min = -1, sec = -1;
    if (input_confirm("  Update duration as well?")) {
        while (1) {
            if (!input_read_int("  New minutes (0-300): ", 0, 300, &min)) return;
            if (!input_read_int("  New seconds (0-59) : ", 0, 59, &sec)) return;
            if (min == 0 && sec == 0) {
                ui_print_warning("Duration must be greater than 00:00.");
                continue;
            }
            break;
        }
    }

    if (library_update_song(&app->library, &app->hash_table, id, title, artist, album, genre, min, sec)) {
        auto_save(app);
        ui_print_success("Song details updated.");
    } else {
        ui_print_error("Update failed.");
    }
}

static void action_check_duplicate(const AppState *app) {
    char title[MAX_TITLE_LEN], artist[MAX_ARTIST_LEN];
    if (!input_read_nonempty("  Enter song title  : ", title, sizeof(title))) return;
    if (!input_read_nonempty("  Enter artist name : ", artist, sizeof(artist))) return;

    if (library_is_duplicate(&app->library, title, artist, 0)) {
        ui_print_warning("Duplicate found! This song already exists in your library.");
    } else {
        ui_print_success("No duplicate found. This song is unique.");
    }
}

static void action_search_by_id(const AppState *app) {
    int id = 0;
    if (!input_read_int("  Enter Song ID to search: ", 1, 999999, &id)) return;
    int bucket = -1, probes = 0;
    SongNode *sn = search_by_id_hash(&app->hash_table, id, &bucket, &probes);

    printf("\n  %sHash Lookup:%s h(%d) = %d %% %d = bucket %d  |  Chain probes: %d\n",
           CLR_ACCENT, CLR_RESET, id, id, HASH_TABLE_SIZE, bucket, probes);
    if (sn) {
        print_song_detail(&sn->data, fav_is_favourite(&app->favourites, id));
    } else {
        ui_print_warning("Song ID not found in Hash Table.");
    }
}

/* ---------------- Submenu 1: Music Library ---------------- */

static void menu_music_library(AppState *app) {
    int choice = -1;
    do {
        ui_clear_screen();
        ui_print_header("MUSIC LIBRARY", "Backed by Singly Linked List + Hash Table");
        printf("  1. Add a new song\n");
        printf("  2. Display all songs\n");
        printf("  3. Delete a song\n");
        printf("  4. Undo last deleted song (Stack: %d)\n", app->undo_stack.count);
        printf("  5. Search song by ID (Hash Table)\n");
        printf("  6. Search song by title (Linear Search)\n");
        printf("  7. Update song information\n");
        printf("  8. Check for duplicate song\n");
        printf("  9. View Hash Table buckets (Collision demo)\n");
        printf("  0. Back to main menu\n");
        ui_print_divider('-', 60);

        if (!input_read_int("  Select option: ", 0, 9, &choice)) return;
        switch (choice) {
            case 1: action_add_song(app); ui_pause(); break;
            case 2:
                ui_print_header("ALL SONGS IN LIBRARY", "Singly Linked List Traversal");
                library_display_all(&app->library, &app->favourites);
                ui_pause();
                break;
            case 3: action_delete_song(app); ui_pause(); break;
            case 4: action_undo_delete(app); ui_pause(); break;
            case 5: action_search_by_id(app); ui_pause(); break;
            case 6: {
                char q[MAX_TITLE_LEN];
                if (input_read_nonempty("  Enter title keyword: ", q, sizeof(q))) {
                    search_linear(&app->library, &app->favourites, SEARCH_BY_TITLE, q, 1);
                }
                ui_pause();
                break;
            }
            case 7: action_update_song(app); ui_pause(); break;
            case 8: action_check_duplicate(app); ui_pause(); break;
            case 9: hash_display_buckets(&app->hash_table); ui_pause(); break;
            case 0: break;
        }
    } while (choice != 0);
}

/* ---------------- Submenu 2: Playlist Management ---------------- */

static void menu_playlists(AppState *app) {
    int choice = -1;
    do {
        ui_clear_screen();
        ui_print_header("PLAYLIST MANAGEMENT", "Each playlist uses a Doubly Linked List");
        printf("  1. Create a new playlist\n");
        printf("  2. Display all playlists\n");
        printf("  3. View songs inside a playlist\n");
        printf("  4. Add a song to a playlist\n");
        printf("  5. Remove a song from a playlist\n");
        printf("  6. Rename a playlist\n");
        printf("  7. Delete a playlist\n");
        printf("  0. Back to main menu\n");
        ui_print_divider('-', 60);

        if (!input_read_int("  Select option: ", 0, 7, &choice)) return;
        switch (choice) {
            case 1: {
                char name[MAX_NAME_LEN];
                if (!input_read_nonempty("  Enter playlist name: ", name, sizeof(name))) break;
                if (strchr(name, '|') != NULL) {
                    ui_print_warning("Playlist name cannot contain the '|' character.");
                    ui_pause();
                    break;
                }
                Playlist *pl = pm_create_playlist(&app->playlists, name, 0);
                if (!pl) {
                    ui_print_warning("A playlist with that name already exists.");
                } else {
                    auto_save(app);
                    char msg[128];
                    snprintf(msg, sizeof(msg), "Created playlist \"%s\" (ID %d).", pl->name, pl->id);
                    ui_print_success(msg);
                }
                ui_pause();
                break;
            }
            case 2:
                pm_display_all(&app->playlists, &app->library, &app->hash_table);
                ui_pause();
                break;
            case 3: {
                if (app->playlists.count == 0) {
                    ui_print_info("No playlists available.");
                    ui_pause();
                    break;
                }
                pm_display_all(&app->playlists, &app->library, &app->hash_table);
                int pid = 0;
                if (!input_read_int("\n  Enter Playlist ID (0 to cancel): ", 0, 999999, &pid) || pid == 0) break;
                Playlist *pl = pm_find_by_id(&app->playlists, pid);
                if (!pl) ui_print_error("Playlist not found.");
                else playlist_display_songs(pl, &app->library, &app->hash_table, &app->favourites);
                ui_pause();
                break;
            }
            case 4: {
                if (app->playlists.count == 0 || app->library.count == 0) {
                    ui_print_warning("Create a playlist and add songs to your library first.");
                    ui_pause();
                    break;
                }
                pm_display_all(&app->playlists, &app->library, &app->hash_table);
                int pid = 0;
                if (!input_read_int("\n  Enter Playlist ID (0 to cancel): ", 0, 999999, &pid) || pid == 0) break;
                Playlist *pl = pm_find_by_id(&app->playlists, pid);
                if (!pl) {
                    ui_print_error("Playlist not found.");
                    ui_pause();
                    break;
                }
                library_display_all(&app->library, &app->favourites);
                int sid = 0;
                if (!input_read_int("\n  Enter Song ID to add (0 to cancel): ", 0, 999999, &sid) || sid == 0) break;
                if (!library_find_by_id(&app->library, &app->hash_table, sid)) {
                    ui_print_error("Song ID does not exist in library.");
                } else {
                    int res = playlist_add_song(pl, sid);
                    if (res == 1) {
                        player_sync_source(&app->player, &app->library, &app->playlists);
                        auto_save(app);
                        ui_print_success("Song added to playlist.");
                    } else if (res == -1) {
                        ui_print_warning("Duplicate prevented: this song is already in the playlist.");
                    } else {
                        ui_print_error("Failed to add song (memory error).");
                    }
                }
                ui_pause();
                break;
            }
            case 5: {
                if (app->playlists.count == 0) {
                    ui_print_info("No playlists available.");
                    ui_pause();
                    break;
                }
                pm_display_all(&app->playlists, &app->library, &app->hash_table);
                int pid = 0;
                if (!input_read_int("\n  Enter Playlist ID (0 to cancel): ", 0, 999999, &pid) || pid == 0) break;
                Playlist *pl = pm_find_by_id(&app->playlists, pid);
                if (!pl) {
                    ui_print_error("Playlist not found.");
                    ui_pause();
                    break;
                }
                if (pl->count == 0) {
                    ui_print_info("This playlist is already empty.");
                    ui_pause();
                    break;
                }
                playlist_display_songs(pl, &app->library, &app->hash_table, &app->favourites);
                int sid = 0;
                if (!input_read_int("\n  Enter Song ID to remove (0 to cancel): ", 0, 999999, &sid) || sid == 0) break;
                if (playlist_remove_song(pl, sid)) {
                    if (app->player.current_playlist_id == pid && app->player.current_song_id == sid) {
                        app->player.current_song_id = 0;
                        app->player.status = PLAYER_STOPPED;
                    }
                    player_sync_source(&app->player, &app->library, &app->playlists);
                    auto_save(app);
                    ui_print_success("Song removed from playlist.");
                } else {
                    ui_print_error("Song not found in this playlist.");
                }
                ui_pause();
                break;
            }
            case 6: {
                if (app->playlists.count == 0) {
                    ui_print_info("No playlists available.");
                    ui_pause();
                    break;
                }
                pm_display_all(&app->playlists, &app->library, &app->hash_table);
                int pid = 0;
                if (!input_read_int("\n  Enter Playlist ID to rename (0 to cancel): ", 0, 999999, &pid) || pid == 0) break;
                char new_name[MAX_NAME_LEN];
                if (!input_read_nonempty("  Enter new playlist name: ", new_name, sizeof(new_name))) break;
                if (strchr(new_name, '|') != NULL) {
                    ui_print_warning("Playlist name cannot contain the '|' character.");
                    ui_pause();
                    break;
                }
                int res = pm_rename_playlist(&app->playlists, pid, new_name);
                if (res == 1) {
                    auto_save(app);
                    ui_print_success("Playlist renamed.");
                } else if (res == -1) {
                    ui_print_warning("Another playlist already uses that name.");
                } else {
                    ui_print_error("Playlist not found.");
                }
                ui_pause();
                break;
            }
            case 7: {
                if (app->playlists.count == 0) {
                    ui_print_info("No playlists available.");
                    ui_pause();
                    break;
                }
                pm_display_all(&app->playlists, &app->library, &app->hash_table);
                int pid = 0;
                if (!input_read_int("\n  Enter Playlist ID to delete (0 to cancel): ", 0, 999999, &pid) || pid == 0) break;
                Playlist *pl = pm_find_by_id(&app->playlists, pid);
                if (!pl) {
                    ui_print_error("Playlist not found.");
                    ui_pause();
                    break;
                }
                char prompt[128];
                snprintf(prompt, sizeof(prompt), "  Permanently delete playlist \"%s\"?", pl->name);
                if (!input_confirm(prompt)) {
                    ui_print_info("Deletion cancelled.");
                    ui_pause();
                    break;
                }
                if (pm_delete_playlist(&app->playlists, pid)) {
                    player_handle_playlist_deleted(&app->player, pid, &app->library, &app->playlists);
                    auto_save(app);
                    ui_print_success("Playlist deleted.");
                }
                ui_pause();
                break;
            }
            case 0: break;
        }
    } while (choice != 0);
}

/* ---------------- Submenu 3b: Upcoming Queue ---------------- */

static void menu_queue(AppState *app) {
    int choice = -1;
    do {
        ui_clear_screen();
        ui_print_header("UPCOMING PLAYBACK QUEUE", "FIFO Queue (First-In, First-Out)");
        queue_display(&app->up_next, &app->library, &app->hash_table);
        printf("\n  1. Add song to queue (Enqueue)\n");
        printf("  2. Remove front song (Dequeue)\n");
        printf("  3. Clear entire queue\n");
        printf("  0. Back to Music Player\n");
        ui_print_divider('-', 60);

        if (!input_read_int("  Select option: ", 0, 3, &choice)) return;
        switch (choice) {
            case 1: {
                if (app->library.count == 0) {
                    ui_print_info("Library is empty.");
                    ui_pause();
                    break;
                }
                library_display_all(&app->library, &app->favourites);
                int sid = 0;
                if (!input_read_int("\n  Enter Song ID to enqueue (0 to cancel): ", 0, 999999, &sid) || sid == 0) break;
                SongNode *sn = library_find_by_id(&app->library, &app->hash_table, sid);
                if (!sn) {
                    ui_print_error("Song ID not found.");
                } else if (queue_enqueue(&app->up_next, sid)) {
                    char msg[256];
                    snprintf(msg, sizeof(msg), "Enqueued \"%s\" to upcoming queue.", sn->data.title);
                    ui_print_success(msg);
                } else {
                    ui_print_error("Memory allocation failed.");
                }
                ui_pause();
                break;
            }
            case 2: {
                int sid = 0;
                if (queue_dequeue(&app->up_next, &sid)) {
                    SongNode *sn = library_find_by_id(&app->library, &app->hash_table, sid);
                    char msg[256];
                    snprintf(msg, sizeof(msg), "Dequeued \"%s\" (ID %d).",
                             sn ? sn->data.title : "Song", sid);
                    ui_print_success(msg);
                } else {
                    ui_print_info("Queue is already empty.");
                }
                ui_pause();
                break;
            }
            case 3:
                if (app->up_next.count == 0) {
                    ui_print_info("Queue is already empty.");
                } else if (input_confirm("  Clear all songs from the queue?")) {
                    queue_clear(&app->up_next);
                    ui_print_success("Queue cleared.");
                }
                ui_pause();
                break;
            case 0: break;
        }
    } while (choice != 0);
}

/* ---------------- Submenu 3: Music Player ---------------- */

static void menu_player(AppState *app) {
    int choice = -1;
    do {
        ui_clear_screen();
        ui_print_header("MUSIC PLAYER", "Doubly Linked List + Circular List + Queue + Stack");
        player_display_status_bar(&app->player, &app->library, &app->hash_table, &app->playlists);
        printf("  1. Play a selected song\n");
        printf("  2. Select active playlist (or Entire Library)\n");
        printf("  3. Next song   (uses Queue -> Shuffle -> DLL/Circular)\n");
        printf("  4. Previous song\n");
        printf("  5. Pause playback\n");
        printf("  6. Resume playback\n");
        printf("  7. Stop playback\n");
        printf("  8. Toggle Shuffle (%s)\n", app->player.shuffle_enabled ? "Currently ON" : "Currently OFF");
        printf("  9. Repeat mode    (%s)\n", player_repeat_text(app->player.repeat_mode));
        printf(" 10. Manage Upcoming Queue (%d queued)\n", app->up_next.count);
        printf(" 11. View Circular Playback Ring\n");
        printf("  0. Back to main menu\n");
        ui_print_divider('-', 60);

        if (!input_read_int("  Select option: ", 0, 11, &choice)) return;
        switch (choice) {
            case 1: {
                if (app->library.count == 0) {
                    ui_print_info("No songs in library to play.");
                    ui_pause();
                    break;
                }
                if (app->player.current_playlist_id > 0) {
                    Playlist *pl = pm_find_by_id(&app->playlists, app->player.current_playlist_id);
                    if (pl && pl->count > 0) {
                        playlist_display_songs(pl, &app->library, &app->hash_table, &app->favourites);
                    } else {
                        library_display_all(&app->library, &app->favourites);
                    }
                } else {
                    library_display_all(&app->library, &app->favourites);
                }
                int sid = 0;
                if (!input_read_int("\n  Enter Song ID to play (0 to cancel): ", 0, 999999, &sid) || sid == 0) break;
                if (player_play_song(&app->player, sid, &app->library, &app->hash_table,
                                     &app->playlists, &app->history)) {
                    auto_save(app);
                    SongNode *sn = library_find_by_id(&app->library, &app->hash_table, sid);
                    char msg[256];
                    snprintf(msg, sizeof(msg), "Now playing: %s - %s",
                             sn->data.title, sn->data.artist);
                    ui_print_success(msg);
                } else {
                    ui_print_error("Song ID not found.");
                }
                ui_pause();
                break;
            }
            case 2: {
                printf("\n  0. Entire Library (%d songs)\n", app->library.count);
                pm_display_all(&app->playlists, &app->library, &app->hash_table);
                int pid = 0;
                if (!input_read_int("\n  Select Playlist ID (0 for Entire Library): ", 0, 999999, &pid)) break;
                if (player_set_playlist(&app->player, pid, &app->library, &app->playlists)) {
                    ui_print_success("Active playback source updated.");
                } else {
                    ui_print_error("Playlist ID not found.");
                }
                ui_pause();
                break;
            }
            case 3: {
                int res = player_next(&app->player, &app->library, &app->hash_table,
                                      &app->playlists, &app->history, &app->up_next);
                if (res == 1) {
                    auto_save(app);
                    SongNode *sn = library_find_by_id(&app->library, &app->hash_table,
                                                      app->player.current_song_id);
                    char msg[256];
                    snprintf(msg, sizeof(msg), "Now playing: %s - %s",
                             sn ? sn->data.title : "?", sn ? sn->data.artist : "?");
                    ui_print_success(msg);
                } else if (res == -1) {
                    ui_print_warning("Reached end of playback. Enable Repeat All for continuous loop.");
                } else {
                    ui_print_warning("No songs available to play.");
                }
                ui_pause();
                break;
            }
            case 4: {
                int res = player_prev(&app->player, &app->library, &app->hash_table,
                                      &app->playlists, &app->history);
                if (res == 1) {
                    auto_save(app);
                    SongNode *sn = library_find_by_id(&app->library, &app->hash_table,
                                                      app->player.current_song_id);
                    char msg[256];
                    snprintf(msg, sizeof(msg), "Now playing: %s - %s",
                             sn ? sn->data.title : "?", sn ? sn->data.artist : "?");
                    ui_print_success(msg);
                } else if (res == -1) {
                    ui_print_warning("Already at the first song. Enable Repeat All to wrap around.");
                } else {
                    ui_print_warning("No songs available to navigate.");
                }
                ui_pause();
                break;
            }
            case 5:
                if (player_pause(&app->player)) ui_print_success("Playback paused.");
                else ui_print_warning("Nothing is currently playing.");
                ui_pause();
                break;
            case 6:
                if (player_resume(&app->player)) ui_print_success("Playback resumed.");
                else ui_print_warning("Playback is not paused.");
                ui_pause();
                break;
            case 7:
                player_stop(&app->player);
                ui_print_success("Playback stopped.");
                ui_pause();
                break;
            case 8: {
                int next_state = !app->player.shuffle_enabled;
                player_set_shuffle(&app->player, next_state, &app->library, &app->playlists);
                ui_print_success(next_state ? "Shuffle enabled (Fisher-Yates order)." : "Shuffle disabled.");
                ui_pause();
                break;
            }
            case 9: {
                printf("\n  1. Disable repeat (Off)\n");
                printf("  2. Repeat current song\n");
                printf("  3. Repeat entire playlist (Circular Loop)\n");
                int r = 0;
                if (!input_read_int("  Select repeat mode: ", 1, 3, &r)) break;
                if (r == 1) player_set_repeat(&app->player, REPEAT_OFF);
                else if (r == 2) player_set_repeat(&app->player, REPEAT_ONE);
                else player_set_repeat(&app->player, REPEAT_ALL);
                char msg[64];
                snprintf(msg, sizeof(msg), "Repeat mode set to: %s",
                         player_repeat_text(app->player.repeat_mode));
                ui_print_success(msg);
                ui_pause();
                break;
            }
            case 10: menu_queue(app); break;
            case 11:
                player_sync_source(&app->player, &app->library, &app->playlists);
                player_display_circular_ring(&app->player, &app->library, &app->hash_table);
                ui_pause();
                break;
            case 0: break;
        }
    } while (choice != 0);
}

/* ---------------- Submenu 4: Favourites ---------------- */

static void menu_favourites(AppState *app) {
    int choice = -1;
    do {
        ui_clear_screen();
        ui_print_header("FAVOURITES", "Your starred songs collection");
        printf("  1. View all favourite songs\n");
        printf("  2. Add a song to favourites\n");
        printf("  3. Remove a song from favourites\n");
        printf("  4. Check if a song is a favourite\n");
        printf("  0. Back to main menu\n");
        ui_print_divider('-', 60);

        if (!input_read_int("  Select option: ", 0, 4, &choice)) return;
        switch (choice) {
            case 1:
                fav_display_all(&app->favourites, &app->library, &app->hash_table);
                ui_pause();
                break;
            case 2: {
                if (app->library.count == 0) {
                    ui_print_info("Library is empty.");
                    ui_pause();
                    break;
                }
                library_display_all(&app->library, &app->favourites);
                int sid = 0;
                if (!input_read_int("\n  Enter Song ID to favourite (0 to cancel): ", 0, 999999, &sid) || sid == 0) break;
                if (!library_find_by_id(&app->library, &app->hash_table, sid)) {
                    ui_print_error("Song ID not found.");
                } else {
                    int res = fav_add(&app->favourites, sid);
                    if (res == 1) {
                        auto_save(app);
                        ui_print_success("Song added to favourites.");
                    } else if (res == -1) {
                        ui_print_warning("Song is already in your favourites.");
                    } else {
                        ui_print_error("Memory allocation failed.");
                    }
                }
                ui_pause();
                break;
            }
            case 3: {
                if (app->favourites.count == 0) {
                    ui_print_info("No favourites to remove.");
                    ui_pause();
                    break;
                }
                fav_display_all(&app->favourites, &app->library, &app->hash_table);
                int sid = 0;
                if (!input_read_int("\n  Enter Song ID to remove (0 to cancel): ", 0, 999999, &sid) || sid == 0) break;
                if (fav_remove(&app->favourites, sid)) {
                    auto_save(app);
                    ui_print_success("Song removed from favourites.");
                } else {
                    ui_print_error("That song is not in favourites.");
                }
                ui_pause();
                break;
            }
            case 4: {
                int sid = 0;
                if (!input_read_int("  Enter Song ID to check: ", 1, 999999, &sid)) break;
                if (!library_find_by_id(&app->library, &app->hash_table, sid)) {
                    ui_print_error("Song ID does not exist in library.");
                } else if (fav_is_favourite(&app->favourites, sid)) {
                    ui_print_success("Yes, this song is in your favourites (*).");
                } else {
                    ui_print_info("No, this song is not a favourite yet.");
                }
                ui_pause();
                break;
            }
            case 0: break;
        }
    } while (choice != 0);
}

/* ---------------- Submenu 5: Recently Played ---------------- */

static void menu_history(AppState *app) {
    int choice = -1;
    do {
        ui_clear_screen();
        ui_print_header("RECENTLY PLAYED", "LIFO Stack-based listening history");
        printf("  1. View recently played songs (Stack)\n");
        printf("  2. Pop latest history entry (Stack Pop)\n");
        printf("  3. View most frequently played songs\n");
        printf("  4. Clear listening history\n");
        printf("  0. Back to main menu\n");
        ui_print_divider('-', 60);

        if (!input_read_int("  Select option: ", 0, 4, &choice)) return;
        switch (choice) {
            case 1:
                history_display(&app->history, &app->library, &app->hash_table);
                ui_pause();
                break;
            case 2: {
                int sid = 0;
                char ts[MAX_TIME_LEN];
                if (history_pop(&app->history, &sid, ts, sizeof(ts))) {
                    auto_save(app);
                    SongNode *sn = library_find_by_id(&app->library, &app->hash_table, sid);
                    char msg[256];
                    snprintf(msg, sizeof(msg), "Popped \"%s\" (played at %s) from Stack.",
                             sn ? sn->data.title : "Removed Song", ts);
                    ui_print_success(msg);
                } else {
                    ui_print_info("History stack is empty.");
                }
                ui_pause();
                break;
            }
            case 3:
                ui_print_header("MOST FREQUENTLY PLAYED", "Ranked using Insertion Sort");
                history_display_most_played(&app->library, &app->favourites, 10);
                ui_pause();
                break;
            case 4:
                if (app->history.count == 0) {
                    ui_print_info("History is already empty.");
                } else if (input_confirm("  Clear all listening history entries?")) {
                    history_clear(&app->history);
                    auto_save(app);
                    ui_print_success("Listening history cleared.");
                }
                ui_pause();
                break;
            case 0: break;
        }
    } while (choice != 0);
}

/* ---------------- Submenu 6: Search and Sort ---------------- */

static void menu_search_sort(AppState *app) {
    int choice = -1;
    do {
        ui_clear_screen();
        ui_print_header("SEARCH AND SORT", "Linear Search, Hash Search, Bubble Sort, Insertion Sort");
        printf("  %sSearching:%s\n", CLR_ACCENT, CLR_RESET);
        printf("  1. Search by Song ID  (Hash Table - O(1) avg)\n");
        printf("  2. Search by Title    (Linear Search - O(n))\n");
        printf("  3. Search by Artist   (Linear Search - O(n))\n");
        printf("  4. Search by Album    (Linear Search - O(n))\n");
        printf("  5. Search by Genre    (Linear Search - O(n))\n");
        printf("\n  %sSorting (preserves library insertion order):%s\n", CLR_ACCENT, CLR_RESET);
        printf("  6. Sort by Title      (Bubble Sort - A to Z)\n");
        printf("  7. Sort by Artist     (Bubble Sort - A to Z)\n");
        printf("  8. Sort by Duration   (Insertion Sort - Shortest first)\n");
        printf("  9. Sort by Plays      (Insertion Sort - Most played first)\n");
        printf("  0. Back to main menu\n");
        ui_print_divider('-', 60);

        if (!input_read_int("  Select option: ", 0, 9, &choice)) return;
        switch (choice) {
            case 1: action_search_by_id(app); ui_pause(); break;
            case 2:
            case 3:
            case 4:
            case 5: {
                char q[MAX_TITLE_LEN];
                const char *labels[] = {"", "", "title", "artist", "album", "genre"};
                char prompt[64];
                snprintf(prompt, sizeof(prompt), "  Enter %s keyword: ", labels[choice]);
                if (input_read_nonempty(prompt, q, sizeof(q))) {
                    search_linear(&app->library, &app->favourites,
                                  (SearchField)(choice - 1), q, 1);
                }
                ui_pause();
                break;
            }
            case 6: display_sorted_songs(&app->library, &app->favourites, SORT_BY_TITLE); ui_pause(); break;
            case 7: display_sorted_songs(&app->library, &app->favourites, SORT_BY_ARTIST); ui_pause(); break;
            case 8: display_sorted_songs(&app->library, &app->favourites, SORT_BY_DURATION); ui_pause(); break;
            case 9: display_sorted_songs(&app->library, &app->favourites, SORT_BY_PLAYS); ui_pause(); break;
            case 0: break;
        }
    } while (choice != 0);
}

/* ---------------- Submenu 8: Save and Load Data ---------------- */

static void menu_file_manager(AppState *app) {
    int choice = -1;
    do {
        ui_clear_screen();
        ui_print_header("SAVE AND LOAD DATA", "Persistent storage inside data/");
        printf("  Files status:\n");
        printf("    %-20s %s\n", SONGS_FILE,      file_exists(SONGS_FILE)      ? "Found" : "Not created yet");
        printf("    %-20s %s\n", PLAYLISTS_FILE,  file_exists(PLAYLISTS_FILE)  ? "Found" : "Not created yet");
        printf("    %-20s %s\n", FAVOURITES_FILE, file_exists(FAVOURITES_FILE) ? "Found" : "Not created yet");
        printf("    %-20s %s\n", HISTORY_FILE,    file_exists(HISTORY_FILE)    ? "Found" : "Not created yet");
        printf("\n  1. Save all data now\n");
        printf("  2. Reload all data from disk\n");
        printf("  3. Reset library to default sample songs\n");
        printf("  0. Back to main menu\n");
        ui_print_divider('-', 60);

        if (!input_read_int("  Select option: ", 0, 3, &choice)) return;
        switch (choice) {
            case 1:
                if (file_save_all(&app->library, &app->playlists, &app->favourites, &app->history)) {
                    app->dirty = 0;
                    ui_print_success("All data saved successfully to data/*.dat.");
                } else {
                    ui_print_error("One or more files could not be saved.");
                }
                ui_pause();
                break;
            case 2: {
                if (!input_confirm("  Reload from disk? Unsaved in-memory changes will be replaced.")) break;
                int first_run = 0;
                int ok = file_load_all(&app->library, &app->hash_table, &app->playlists,
                                       &app->favourites, &app->history, &first_run);
                player_sync_source(&app->player, &app->library, &app->playlists);
                if (first_run) {
                    ui_print_warning("Data files were missing; keeping current in-memory library.");
                } else if (ok) {
                    ui_print_success("Data reloaded successfully from disk.");
                } else {
                    ui_print_warning("Loaded with warnings: one or more files were corrupted or unreadable.");
                }
                ui_pause();
                break;
            }
            case 3:
                if (!input_confirm("  Replace all current songs and playlists with sample data?")) break;
                library_free(&app->library, &app->hash_table);
                pm_free(&app->playlists);
                fav_free(&app->favourites);
                history_clear(&app->history);
                undo_clear(&app->undo_stack);
                queue_clear(&app->up_next);
                player_free(&app->player);
                player_init(&app->player);
                seed_starter_collections(app);
                ui_print_success("Sample data restored and saved.");
                ui_pause();
                break;
            case 0: break;
        }
    } while (choice != 0);
}

/* ---------------- Main Menu ---------------- */

static void display_main_menu(const AppState *app) {
    ui_clear_screen();
    printf("\n");
    printf("%s========================================%s\n", CLR_ACCENT, CLR_RESET);
    printf("%s        MUSIC PLAYLIST MANAGER%s\n", CLR_BOLD, CLR_RESET);
    printf("%s       Your Personal Music Library%s\n", CLR_DIM, CLR_RESET);
    printf("%s========================================%s\n\n", CLR_ACCENT, CLR_RESET);

    printf("  1. Music Library\n");
    printf("  2. Playlist Management\n");
    printf("  3. Music Player\n");
    printf("  4. Favourites\n");
    printf("  5. Recently Played\n");
    printf("  6. Search and Sort Songs\n");
    printf("  7. Playlist Statistics\n");
    printf("  8. Save and Load Data\n");
    printf("  9. Exit\n\n");

    printf("%s========================================%s\n", CLR_ACCENT, CLR_RESET);
    player_display_status_bar(&app->player, &app->library, &app->hash_table, &app->playlists);
}

int main(void) {
    ui_init();

    AppState app;
    memset(&app, 0, sizeof(app));
    library_init(&app.library);
    hash_init(&app.hash_table);
    pm_init(&app.playlists);
    player_init(&app.player);
    history_init(&app.history, MAX_HISTORY_SIZE);
    undo_init(&app.undo_stack);
    queue_init(&app.up_next);
    fav_init(&app.favourites);

    int first_run = 0;
    int load_ok = file_load_all(&app.library, &app.hash_table, &app.playlists,
                                &app.favourites, &app.history, &first_run);
    if (first_run && app.library.count == 0) {
        seed_starter_collections(&app);
    } else {
        player_sync_source(&app.player, &app.library, &app.playlists);
        if (!load_ok) {
            ui_print_warning("Some saved files could not be read cleanly. Starting with valid records.");
        }
    }

    show_welcome_screen(first_run);

    int choice = -1;
    while (1) {
        display_main_menu(&app);
        if (!input_read_int("  Enter your choice (1-9): ", 1, 9, &choice)) {
            break; /* Graceful exit on EOF */
        }

        switch (choice) {
            case 1: menu_music_library(&app); break;
            case 2: menu_playlists(&app);     break;
            case 3: menu_player(&app);        break;
            case 4: menu_favourites(&app);    break;
            case 5: menu_history(&app);       break;
            case 6: menu_search_sort(&app);   break;
            case 7:
                ui_clear_screen();
                stats_display(&app.library, &app.hash_table, &app.playlists,
                              &app.favourites, &app.history, &app.up_next);
                ui_pause();
                break;
            case 8: menu_file_manager(&app);  break;
            case 9:
                if (file_save_all(&app.library, &app.playlists, &app.favourites, &app.history)) {
                    ui_print_success("All data saved safely. Goodbye!");
                } else {
                    ui_print_warning("Could not save one or more files before exiting.");
                }
                goto cleanup;
        }
    }

cleanup:
    player_free(&app.player);
    queue_free(&app.up_next);
    undo_free(&app.undo_stack);
    history_free(&app.history);
    fav_free(&app.favourites);
    pm_free(&app.playlists);
    library_free(&app.library, &app.hash_table);
    return 0;
}
