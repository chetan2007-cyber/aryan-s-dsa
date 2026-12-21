# Testing Report — Music Playlist Management System

**Compiler:** GCC 16.2.0 (MinGW-W64 x86_64-ucrt-posix-seh, WinLibs r3)  
**Compile Flags:** `-std=c11 -Wall -Wextra -Wpedantic -O2 -Iinclude`  
**Build Warnings / Errors:** **0 errors, 0 warnings** (both `MusicManager.exe` and `tests/test_suite.exe`)

---

## 1. Automated Test Suite Results (`tests/test_suite.c`)

Command executed:
```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 -Iinclude `
  src/utils.c src/hash_table.c src/music_library.c src/playlist.c `
  src/player.c src/history.c src/queue.c src/favourites.c `
  src/search_sort.c src/statistics.c src/file_manager.c `
  tests/test_suite.c -o tests/test_suite.exe
.\tests\test_suite.exe
```

Result: **`85 passed, 0 failed`**

| Test Group | Scenarios Verified | Status |
|---|---|---|
| Singly Linked List & Undo Stack | Empty library handling, validation (empty title, `00:00`, seconds >= 60), insert with auto-ID, case-insensitive duplicate detection, update in place, delete with Hash Table sync, Undo Stack push/pop restore with original ID | PASS |
| Hash Table Chaining & Collisions | Forced collision (`IDs 1, 32, 63` all map to bucket `1` mod `31`), chain length `3`, `2` collision inserts tracked, probe count `3` for tail node, delete middle node in collision chain leaving others intact | PASS |
| Doubly Linked List (Playlists) | Create multiple playlists, duplicate playlist name prevention, add songs, duplicate song prevention, `prev`/`next` pointer integrity, total duration calculation, middle node removal relinking, rename, delete | PASS |
| Player (Circular, DLL, Shuffle, Repeat, Queue) | Circular Linked List invariant (`tail->next == head`), play/pause/resume/stop state transitions, forward/backward navigation, end-of-playlist stop on Repeat Off, Repeat All circular wrap-around (`3 -> 1` and `1 -> 3`), Repeat One, FIFO Queue priority before playlist, Fisher-Yates Shuffle initialization and traversal, History Stack LIFO top & pop | PASS |
| Search, Sort, Favourites & Statistics | Linear search by artist/genre/album/missing title, Bubble Sort ascending by title, Insertion Sort ascending by duration, Insertion Sort descending by play count, Favourites add/duplicate-prevention/remove, Stats counts/most-played/top-artist | PASS |
| File Persistence | Binary `songs.dat` save/reload (`12` songs), text `playlists.dat` save/reload (including DLL song links), text `favourites.dat` save/reload, text `history.dat` save/reload preserving LIFO stack order, graceful `-1` return on missing file | PASS |

---

## 2. End-to-End Interactive CLI Verification

Verified directly against `MusicManager.exe`:

| Scenario | Observed Result | Status |
|---|---|---|
| First launch (no `data/songs.dat`) | Auto-seeded 12 sample songs, 2 starter playlists (`Top Hits`, `Chill Vibes`), 3 favourites, 3 history entries, and created all 4 `data/*.dat` files | PASS |
| Invalid menu input (`abc`, `99`) | Printed clean warning messages without crashing or looping infinitely | PASS |
| Library display & Hash Table buckets | Properly aligned columns, `12/31` buckets shown with chaining representation | PASS |
| Playlist view & duration calculation | Displayed playlists, song counts, and accurate total durations (`Top Hits`: `18:07`, `Chill Vibes`: `16:47`) | PASS |
| Player playback, Queue, Circular Ring | Played `Blinding Lights`, incremented play count (`15 -> 17`), recorded history entries, displayed circular ring wrap-around | PASS |
| Restart persistence check | Reloaded saved state (`Saved library data loaded successfully.`), retained `12` songs, `2` playlists, `3` favourites, `6` history entries, and `Blinding Lights (17 plays)` | PASS |
| Clean Exit (`9`) | Saved all 4 files cleanly and freed all heap memory | PASS |
| Reset to default sample data (`8 -> 3`) | Cleanly restored starter sample library and playlists for fresh user launch | PASS |

---

## 3. Issues Discovered & Fixed During Testing

1. **Compiler Warning (`-Wformat-truncation` in `src/main.c`):** 8 status message buffers were `char msg[160]` where formatted song title + artist strings could theoretically reach 215 bytes. Resized all 8 buffers to `char msg[256]`, achieving **0 warnings** under `-std=c11 -Wall -Wextra -Wpedantic -O2`.
2. **PowerShell Pipe BOM Note:** PowerShell 5.1 prepends a UTF-8 BOM when piping strings into native `.exe` programs; verified interactive restart persistence using `cmd /c "(echo 7 & echo 9) | MusicManager.exe"` as well as normal console input.
