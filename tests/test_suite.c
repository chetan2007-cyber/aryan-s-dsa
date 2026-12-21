/* Automated Unit & Integration Test Suite for Music Playlist Manager */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

static int g_tests_passed = 0;
static int g_tests_failed = 0;

#define CHECK(cond, msg) do { \
    if (cond) { \
        g_tests_passed++; \
    } else { \
        g_tests_failed++; \
        fprintf(stderr, "  [FAIL] %s (line %d)\n", msg, __LINE__); \
    } \
} while (0)

static Song make_song(int id, const char *title, const char *artist,
                      const char *album, const char *genre,
                      int min, int sec, int plays) {
    Song s;
    memset(&s, 0, sizeof(s));
    s.id = id;
    str_copy_safe(s.title, title, MAX_TITLE_LEN);
    str_copy_safe(s.artist, artist, MAX_ARTIST_LEN);
    str_copy_safe(s.album, album, MAX_ALBUM_LEN);
    str_copy_safe(s.genre, genre, MAX_GENRE_LEN);
    s.duration_min = min;
    s.duration_sec = sec;
    s.play_count = plays;
    return s;
}

static void test_library_and_undo(void) {
    printf("Testing Singly Linked List (Music Library) & Undo Stack...\n");
    MusicLibrary lib;
    HashTable ht;
    UndoStack us;
    library_init(&lib);
    hash_init(&ht);
    undo_init(&us);

    /* Empty library edge cases */
    CHECK(lib.count == 0, "Empty library count is 0");
    CHECK(library_delete_song(&lib, &ht, 99, NULL) == 0, "Delete from empty library returns 0");
    CHECK(library_find_by_id(&lib, &ht, 1) == NULL, "Find in empty library returns NULL");

    /* Validation */
    Song bad = make_song(0, "", "Artist", "Album", "Pop", 3, 10, 0);
    CHECK(library_validate_song(&bad) == 0, "Empty title fails validation");
    Song bad_dur = make_song(0, "Title", "Artist", "Album", "Pop", 0, 0, 0);
    CHECK(library_validate_song(&bad_dur) == 0, "00:00 duration fails validation");
    Song bad_sec = make_song(0, "Title", "Artist", "Album", "Pop", 2, 65, 0);
    CHECK(library_validate_song(&bad_sec) == 0, "Seconds >= 60 fails validation");

    /* Insert & duplicate check */
    Song s1 = make_song(0, "Perfect", "Ed Sheeran", "Divide", "Pop", 4, 23, 5);
    Song s2 = make_song(0, "Believer", "Imagine Dragons", "Evolve", "Rock", 3, 24, 9);
    SongNode *n1 = library_insert_song(&lib, &ht, &s1, 1);
    SongNode *n2 = library_insert_song(&lib, &ht, &s2, 1);
    CHECK(n1 != NULL && n1->data.id == 1, "First song assigned ID 1");
    CHECK(n2 != NULL && n2->data.id == 2, "Second song assigned ID 2");
    CHECK(lib.count == 2 && ht.count == 2, "Library and Hash Table counts stay synced");
    CHECK(library_is_duplicate(&lib, "perfect", "ed sheeran", 0) == 1, "Case-insensitive duplicate detected");
    CHECK(library_is_duplicate(&lib, "Perfect", "Ed Sheeran", 1) == 0, "Self ID ignored in duplicate check");

    /* Update */
    CHECK(library_update_song(&lib, &ht, 1, "Perfect (Acoustic)", NULL, NULL, "Acoustic", 4, 15) == 1, "Update succeeds");
    CHECK(strcmp(library_find_by_id(&lib, &ht, 1)->data.title, "Perfect (Acoustic)") == 0, "Updated title reflected");

    /* Delete & Undo */
    Song deleted;
    CHECK(library_delete_song(&lib, &ht, 1, &deleted) == 1, "Delete existing song succeeds");
    CHECK(lib.count == 1 && ht.count == 1, "Hash Table updated after delete");
    CHECK(library_find_by_id(&lib, &ht, 1) == NULL, "Deleted song not in Hash Table");
    CHECK(undo_push(&us, &deleted) == 1, "Push deleted song to Undo Stack");

    Song restored;
    CHECK(undo_pop(&us, &restored) == 1, "Pop deleted song from Undo Stack");
    SongNode *rn = library_insert_song(&lib, &ht, &restored, 0);
    CHECK(rn != NULL && rn->data.id == 1 && lib.count == 2, "Undo restores song with original ID");

    undo_free(&us);
    library_free(&lib, &ht);
}

static void test_hash_table_collisions(void) {
    printf("Testing Hash Table Chaining & Collision Handling...\n");
    MusicLibrary lib;
    HashTable ht;
    library_init(&lib);
    hash_init(&ht);

    /* Force collision: IDs 1, 32, and 63 all hash to bucket 1 (mod 31) */
    Song a = make_song(1,  "Song A", "Artist", "Alb", "Pop", 3, 0, 1);
    Song b = make_song(32, "Song B", "Artist", "Alb", "Pop", 3, 0, 2);
    Song c = make_song(63, "Song C", "Artist", "Alb", "Pop", 3, 0, 3);
    library_insert_song(&lib, &ht, &a, 0);
    library_insert_song(&lib, &ht, &b, 0);
    library_insert_song(&lib, &ht, &c, 0);

    int used = 0, max_chain = 0, collisions = 0;
    hash_stats(&ht, &used, &max_chain, &collisions);
    CHECK(used == 1, "All 3 colliding IDs landed in 1 bucket");
    CHECK(max_chain == 3, "Chain length is 3");
    CHECK(collisions == 2, "2 collision inserts recorded");

    int bucket = -1, probes = 0;
    SongNode *found = hash_search(&ht, 1, &bucket, &probes);
    CHECK(found != NULL && found->data.id == 1 && bucket == 1 && probes == 3,
          "Oldest colliding node found at tail of chain in 3 probes");

    CHECK(library_delete_song(&lib, &ht, 32, NULL) == 1, "Delete middle node in collision chain");
    CHECK(hash_search(&ht, 32, NULL, NULL) == NULL, "Deleted colliding ID missing");
    CHECK(hash_search(&ht, 1, NULL, NULL) != NULL && hash_search(&ht, 63, NULL, NULL) != NULL,
          "Remaining colliding nodes intact");

    library_free(&lib, &ht);
}

static void test_playlists_dll(void) {
    printf("Testing Doubly Linked List (Playlists)...\n");
    MusicLibrary lib;
    HashTable ht;
    PlaylistManager pm;
    library_init(&lib);
    hash_init(&ht);
    pm_init(&pm);
    library_load_sample_data(&lib, &ht);

    Playlist *pl1 = pm_create_playlist(&pm, "Road Trip", 0);
    Playlist *pl2 = pm_create_playlist(&pm, "Workout", 0);
    CHECK(pl1 != NULL && pl2 != NULL && pm.count == 2, "Created multiple playlists");
    CHECK(pm_create_playlist(&pm, "road trip", 0) == NULL, "Duplicate playlist name prevented");

    CHECK(playlist_add_song(pl1, 1) == 1, "Add song 1 to playlist");
    CHECK(playlist_add_song(pl1, 2) == 1, "Add song 2 to playlist");
    CHECK(playlist_add_song(pl1, 3) == 1, "Add song 3 to playlist");
    CHECK(playlist_add_song(pl1, 2) == -1, "Duplicate song prevented in playlist");
    CHECK(pl1->count == 3, "Playlist song count is 3");
    CHECK(pl1->head->next->prev == pl1->head, "DLL prev link points back to head");
    CHECK(pl1->tail->prev->song_id == 2, "DLL tail->prev points to middle node");

    CHECK(playlist_total_duration_sec(pl1, &lib, &ht) == (263 + 200 + 233),
          "Total playlist duration accurate");

    CHECK(playlist_remove_song(pl1, 2) == 1, "Remove middle song from playlist");
    CHECK(pl1->head->next == pl1->tail && pl1->tail->prev == pl1->head,
          "DLL links relinked properly after middle removal");

    CHECK(pm_rename_playlist(&pm, pl2->id, "Gym Hits") == 1, "Rename playlist succeeds");
    CHECK(pm_delete_playlist(&pm, pl2->id) == 1 && pm.count == 1, "Delete playlist succeeds");

    pm_free(&pm);
    library_free(&lib, &ht);
}

static void test_player_circular_shuffle_repeat_queue(void) {
    printf("Testing Player (Circular List, DLL Nav, Shuffle, Repeat, Queue)...\n");
    MusicLibrary lib;
    HashTable ht;
    PlaylistManager pm;
    MusicPlayer player;
    HistoryStack hs;
    SongQueue q;

    library_init(&lib);
    hash_init(&ht);
    pm_init(&pm);
    player_init(&player);
    history_init(&hs, MAX_HISTORY_SIZE);
    queue_init(&q);
    library_load_sample_data(&lib, &ht);

    Playlist *pl = pm_create_playlist(&pm, "TestMix", 0);
    playlist_add_song(pl, 1);
    playlist_add_song(pl, 2);
    playlist_add_song(pl, 3);

    CHECK(player_set_playlist(&player, pl->id, &lib, &pm) == 1, "Active playlist set");
    CHECK(player.ring.count == 3 && player.ring.tail->next == player.ring.head,
          "Circular Linked List wraps tail->next to head");

    CHECK(player_play_song(&player, 1, &lib, &ht, &pm, &hs) == 1, "Play song 1");
    CHECK(player.status == PLAYER_PLAYING, "Status is PLAYING");
    CHECK(player_pause(&player) == 1 && player.status == PLAYER_PAUSED, "Pause works");
    CHECK(player_resume(&player) == 1 && player.status == PLAYER_PLAYING, "Resume works");

    /* Normal forward/prev DLL navigation */
    CHECK(player_next(&player, &lib, &ht, &pm, &hs, &q) == 1 && player.current_song_id == 2, "Next -> 2");
    CHECK(player_next(&player, &lib, &ht, &pm, &hs, &q) == 1 && player.current_song_id == 3, "Next -> 3");
    CHECK(player_next(&player, &lib, &ht, &pm, &hs, &q) == -1, "Stop at end when Repeat Off");

    /* Circular wrap-around with Repeat All */
    player_set_repeat(&player, REPEAT_ALL);
    CHECK(player_next(&player, &lib, &ht, &pm, &hs, &q) == 1 && player.current_song_id == 1,
          "Repeat All wraps 3 -> 1 via Circular List");
    CHECK(player_prev(&player, &lib, &ht, &pm, &hs) == 1 && player.current_song_id == 3,
          "Repeat All prev wraps 1 -> 3");

    /* Repeat One */
    player_set_repeat(&player, REPEAT_ONE);
    CHECK(player_next(&player, &lib, &ht, &pm, &hs, &q) == 1 && player.current_song_id == 3,
          "Repeat One stays on current song");

    /* Queue FIFO priority */
    player_set_repeat(&player, REPEAT_OFF);
    CHECK(queue_enqueue(&q, 10) == 1 && queue_enqueue(&q, 8) == 1, "Enqueue 10, 8");
    CHECK(player_next(&player, &lib, &ht, &pm, &hs, &q) == 1 && player.current_song_id == 10,
          "Queue FIFO plays 10 first");
    CHECK(player_next(&player, &lib, &ht, &pm, &hs, &q) == 1 && player.current_song_id == 8,
          "Queue FIFO plays 8 second");
    CHECK(q.count == 0, "Queue empty after dequeuing both");

    /* Shuffle mode */
    player_set_playlist(&player, pl->id, &lib, &pm);
    player_set_shuffle(&player, 1, &lib, &pm);
    player_set_repeat(&player, REPEAT_ALL);
    CHECK(player.shuffle_enabled == 1 && player.shuffle_len == 3, "Shuffle array initialized");
    CHECK(player_next(&player, &lib, &ht, &pm, &hs, &q) == 1, "Shuffle next succeeds");

    /* History stack LIFO verification */
    int top_id = 0;
    CHECK(history_peek(&hs, &top_id, NULL, 0) == 1 && top_id == player.current_song_id,
          "History Stack top matches most recently played song");
    CHECK(history_pop(&hs, &top_id, NULL, 0) == 1, "History pop succeeds");

    player_stop(&player);
    CHECK(player.status == PLAYER_STOPPED, "Stop sets status STOPPED");

    player_free(&player);
    queue_free(&q);
    history_free(&hs);
    pm_free(&pm);
    library_free(&lib, &ht);
}

static void test_search_sort_favs_stats(void) {
    printf("Testing Search, Sort, Favourites & Statistics...\n");
    MusicLibrary lib;
    HashTable ht;
    PlaylistManager pm;
    FavouritesList favs;
    HistoryStack hs;
    SongQueue q;

    library_init(&lib);
    hash_init(&ht);
    pm_init(&pm);
    fav_init(&favs);
    history_init(&hs, MAX_HISTORY_SIZE);
    queue_init(&q);
    library_load_sample_data(&lib, &ht);

    /* Linear Search */
    CHECK(search_linear(&lib, &favs, SEARCH_BY_ARTIST, "Ed Sheeran", 0) == 2, "Artist search finds 2 songs");
    CHECK(search_linear(&lib, &favs, SEARCH_BY_GENRE, "Pop", 0) >= 5, "Genre search finds Pop songs");
    CHECK(search_linear(&lib, &favs, SEARCH_BY_ALBUM, "Divide", 0) == 2, "Album search finds Divide");
    CHECK(search_linear(&lib, &favs, SEARCH_BY_TITLE, "NonexistentXYZ", 0) == 0, "Missing title returns 0");

    /* Bubble Sort by Title */
    int n = 0;
    Song **arr = collect_song_array(&lib, &n);
    int comps = 0, swaps = 0;
    sort_bubble(arr, n, SORT_BY_TITLE, &comps, &swaps);
    int sorted_ok = 1;
    for (int i = 0; i < n - 1; i++) {
        if (str_casecmp(arr[i]->title, arr[i + 1]->title) > 0) sorted_ok = 0;
    }
    CHECK(sorted_ok && comps > 0, "Bubble Sort orders titles A-Z");

    /* Insertion Sort by Duration ascending */
    sort_insertion(arr, n, SORT_BY_DURATION, &comps, &swaps);
    sorted_ok = 1;
    for (int i = 0; i < n - 1; i++) {
        if (song_total_seconds(arr[i]) > song_total_seconds(arr[i + 1])) sorted_ok = 0;
    }
    CHECK(sorted_ok, "Insertion Sort orders duration ascending");

    /* Insertion Sort by Plays descending */
    sort_insertion(arr, n, SORT_BY_PLAYS, &comps, &swaps);
    CHECK(arr[0]->play_count >= arr[n - 1]->play_count && arr[0]->id == 2,
          "Insertion Sort ranks Blinding Lights (15 plays) first");
    free(arr);

    /* Favourites */
    CHECK(fav_add(&favs, 1) == 1 && fav_is_favourite(&favs, 1) == 1, "Add favourite works");
    CHECK(fav_add(&favs, 1) == -1, "Duplicate favourite prevented");
    CHECK(fav_remove(&favs, 1) == 1 && fav_is_favourite(&favs, 1) == 0, "Remove favourite works");
    fav_add(&favs, 2);

    /* Statistics */
    LibraryStats st;
    stats_compute(&lib, &ht, &pm, &favs, &hs, &q, &st);
    CHECK(st.total_songs == 12, "Stats total_songs == 12");
    CHECK(st.total_favourites == 1, "Stats total_favourites == 1");
    CHECK(st.most_played_id == 2 && st.most_played_count == 15, "Stats identifies most played song");
    CHECK(st.top_artist_songs == 2, "Stats identifies top artist song count");

    queue_free(&q);
    history_free(&hs);
    fav_free(&favs);
    pm_free(&pm);
    library_free(&lib, &ht);
}

static void test_file_persistence(void) {
    printf("Testing File Persistence (Save, Reload, Missing/Corrupt Handling)...\n");
    const char *ts_songs = "data/_test_songs.dat";
    const char *ts_pl    = "data/_test_playlists.dat";
    const char *ts_fav   = "data/_test_favs.dat";
    const char *ts_hist  = "data/_test_hist.dat";

    file_ensure_data_dir();

    MusicLibrary lib1, lib2;
    HashTable ht1, ht2;
    PlaylistManager pm1, pm2;
    FavouritesList fav1, fav2;
    HistoryStack hs1, hs2;

    library_init(&lib1); hash_init(&ht1); pm_init(&pm1); fav_init(&fav1); history_init(&hs1, 50);
    library_init(&lib2); hash_init(&ht2); pm_init(&pm2); fav_init(&fav2); history_init(&hs2, 50);

    library_load_sample_data(&lib1, &ht1);
    Playlist *p = pm_create_playlist(&pm1, "Focus", 0);
    playlist_add_song(p, 1);
    playlist_add_song(p, 5);
    fav_add(&fav1, 2);
    fav_add(&fav1, 8);
    history_push(&hs1, 1, "2026-12-20 10:00:00");
    history_push(&hs1, 2, "2026-12-20 10:05:00");

    CHECK(file_save_songs(&lib1, ts_songs) == 1, "Save songs.dat succeeds");
    CHECK(file_save_playlists(&pm1, ts_pl) == 1, "Save playlists.dat succeeds");
    CHECK(file_save_favourites(&fav1, ts_fav) == 1, "Save favourites.dat succeeds");
    CHECK(file_save_history(&hs1, ts_hist) == 1, "Save history.dat succeeds");

    int c = 0;
    CHECK(file_load_songs(&lib2, &ht2, ts_songs, &c) == 1 && c == 12, "Load songs.dat restores 12 songs");
    CHECK(file_load_playlists(&pm2, &lib2, &ht2, ts_pl, &c) == 1 && pm2.count == 1 && pm2.head->count == 2,
          "Load playlists.dat restores playlist and DLL songs");
    CHECK(file_load_favourites(&fav2, &lib2, &ht2, ts_fav, &c) == 1 && fav2.count == 2,
          "Load favourites.dat restores favourites");
    CHECK(file_load_history(&hs2, &lib2, &ht2, ts_hist, &c) == 1 && hs2.count == 2,
          "Load history.dat restores history");
    int top = 0;
    CHECK(history_peek(&hs2, &top, NULL, 0) == 1 && top == 2,
          "History LIFO order preserved across save/load");

    /* Missing file graceful check */
    CHECK(file_load_songs(&lib2, &ht2, "data/_does_not_exist.dat", &c) == -1,
          "Missing file handled gracefully (-1)");

    remove(ts_songs); remove(ts_pl); remove(ts_fav); remove(ts_hist);

    history_free(&hs1); fav_free(&fav1); pm_free(&pm1); library_free(&lib1, &ht1);
    history_free(&hs2); fav_free(&fav2); pm_free(&pm2); library_free(&lib2, &ht2);
}

int main(void) {
    printf("\n=== Music Playlist Manager Automated Test Suite ===\n\n");
    test_library_and_undo();
    test_hash_table_collisions();
    test_playlists_dll();
    test_player_circular_shuffle_repeat_queue();
    test_search_sort_favs_stats();
    test_file_persistence();

    printf("\n=== Results: %d passed, %d failed ===\n", g_tests_passed, g_tests_failed);
    return (g_tests_failed == 0) ? 0 : 1;
}
