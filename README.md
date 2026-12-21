# Music Playlist Management System

A minimalist, menu-driven **Music Playlist Management System** built in **pure C (C11)** as an academic **Data Structures and Algorithms (DSA)** mini project.

It demonstrates the practical, real-world use of multiple core data structures and algorithms working together in a clean terminal interface with persistent file storage.

---

## 1. Project Objectives

- Build a functional personal music library and playlist manager purely in C.
- Implement genuine, synchronized data structures (not just arrays disguised with comments).
- Provide clean terminal UX, safe input validation, and graceful error handling.
- Persist user data reliably across application restarts.
- Make the codebase modular, readable, and easy to explain during a college viva.

## 2. Features

- **Music Library**: Add, display, update, delete (with confirmation), undo last deletion, duplicate detection, and hash bucket viewer.
- **Playlist Management**: Create multiple playlists, rename, delete, add/remove songs (duplicates prevented), view songs, calculate total duration.
- **Music Player Simulation**: Play selected track, next/previous navigation, pause, resume, stop, active playlist selection, shuffle (Fisher-Yates), repeat modes (Off / One / All), and an upcoming playback queue.
- **Favourites**: Add, remove, check, and view starred songs.
- **Recently Played History**: Stack-based LIFO history with timestamps, pop latest entry, most-played ranking, and clear history.
- **Search & Sort**: Hash-based search by Song ID, linear search by title/artist/album/genre, Bubble Sort (title/artist), and Insertion Sort (duration/play count) with comparison & swap counts.
- **Playlist Statistics**: Total songs, playlists, favourites, history/queue sizes, durations, most played song, top artist, and hash table collision diagnostics.
- **Persistence**: Safe auto-save and manual save/load across `data/songs.dat`, `data/playlists.dat`, `data/favourites.dat`, and `data/history.dat`.

## 3. Technologies Used

- **Language**: C (C11 standard)
- **Compiler**: GCC (MinGW-w64 / WinLibs on Windows, GCC on Linux/macOS)
- **Standard Libraries**: `<stdio.h>`, `<stdlib.h>`, `<string.h>`, `<ctype.h>`, `<errno.h>`, `<limits.h>`, `<time.h>`
- **Platform Helpers**: Optional `<windows.h>` / `<direct.h>` guarded with `#ifdef _WIN32` for UTF-8 and ANSI color support.

## 4. Data Structures Implemented

| Data Structure | Where Used | Purpose |
|---|---|---|
| **Singly Linked List** | Main Music Library (`music_library.c`) | Stores all songs dynamically with tail pointer for O(1) appends |
| **Hash Table (Chaining)** | Song ID Index (`hash_table.c`) | Fast O(1) average lookup by Song ID; handles collisions with linked-list chains (`M = 31`) |
| **Doubly Linked List** | Playlists (`playlist.c`) | Bidirectional prev/next track navigation and O(1) unlink once found |
| **Circular Linked List** | Player Playback Ring (`player.c`) | `tail->next == head` supports continuous wrap-around playback |
| **Stack (LIFO)** | History & Undo (`history.c`) | Tracks recently played songs (most recent on top) and restores deleted songs |
| **Queue (FIFO)** | Upcoming Playback (`queue.c`) | Plays queued songs in First-In, First-Out order before normal progression |
| **Singly Linked List** | Favourites (`favourites.c`) | Maintains unique starred Song IDs |

## 5. Algorithms Implemented

- **Hash Search** (`h(id) = |id| % 31` with separate chaining) — fast Song ID lookups.
- **Linear Search** (case-insensitive substring match) — searching by title, artist, album, and genre.
- **Bubble Sort** (with early-exit optimization) — sorting songs alphabetically by title or artist.
- **Insertion Sort** (stable) — sorting songs by duration (ascending) and play count (descending).
- **Fisher-Yates Shuffle** — unbiased random playback order generation.

## 6. Time Complexity Analysis

| Operation | Data Structure / Algorithm | Best | Average | Worst | Space |
|---|---|---|---|---|---|
| Add Song to Library | Singly Linked List (tail ptr) | O(1) | O(1) | O(1) | O(1) |
| Delete Song by ID | SLL + Hash Table | O(1) | O(n) | O(n) | O(1) |
| Search by Song ID | Hash Table (Chaining) | O(1) | O(1) | O(n) | O(1) |
| Search by Title/Artist/Album/Genre | Linear Search | O(1) | O(n) | O(n) | O(1) |
| Playlist Next / Prev | Doubly Linked List | O(1) | O(1) | O(1) | O(1) |
| Continuous Wrap-Around | Circular Linked List | O(1) | O(1) | O(1) | O(1) |
| Push / Pop History | Stack | O(1) | O(1) | O(1) | O(1) |
| Enqueue / Dequeue Up Next | Queue | O(1) | O(1) | O(1) | O(1) |
| Sort by Title / Artist | Bubble Sort (early exit) | O(n) | O(n^2) | O(n^2) | O(1) |
| Sort by Duration / Plays | Insertion Sort | O(n) | O(n^2) | O(n^2) | O(1) |
| Shuffle Playlist | Fisher-Yates | O(n) | O(n) | O(n) | O(n) |

## 7. Project Folder Structure

```text
MusicPlaylistManager/
|-- src/
|   |-- main.c              (Application entry point & interactive menus)
|   |-- utils.c             (Safe input, ANSI theme, formatting helpers)
|   |-- hash_table.c        (Hash Table with separate chaining)
|   |-- music_library.c     (Singly Linked List library + sample data)
|   |-- playlist.c          (Doubly Linked List playlists)
|   |-- player.c            (Circular Linked List playback + shuffle/repeat)
|   |-- history.c           (Recently Played Stack + Undo Delete Stack)
|   |-- queue.c             (FIFO Upcoming Songs Queue)
|   |-- favourites.c        (Favourites linked list)
|   |-- search_sort.c       (Linear/Hash search, Bubble & Insertion Sort)
|   |-- statistics.c        (Library & playlist stats + hash diagnostics)
|   |-- file_manager.c      (Binary & text persistence with safe writes)
|-- include/                (Matching header files with include guards)
|-- data/                   (Auto-created persistent .dat storage files)
|   |-- songs.dat           (Binary: header + Song structs via fwrite/fread)
|   |-- playlists.dat       (Text: PLAYLIST/SONG/END records via fprintf/fgets)
|   |-- favourites.dat      (Text: favourite Song IDs via fprintf/fscanf)
|   |-- history.dat         (Text: top-to-bottom stack entries via fprintf/fgets)
|-- tests/
|   |-- test_suite.c        (Automated unit & integration test suite)
|-- README.md
|-- DSA_VIVA_GUIDE.md
|-- TESTING_REPORT.md
|-- Makefile
|-- .gitignore
```

## 8. Compilation Instructions (Windows / VS Code Terminal)

```powershell
gcc -Iinclude src/*.c -o MusicManager.exe
```

For strict warning checks:

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 -Iinclude src/*.c -o MusicManager.exe
```

## 9. Running the Application

```powershell
.\MusicManager.exe
```

To run the automated test suite:

```powershell
gcc -std=c11 -Wall -Wextra -Iinclude src/utils.c src/hash_table.c src/music_library.c src/playlist.c src/player.c src/history.c src/queue.c src/favourites.c src/search_sort.c src/statistics.c src/file_manager.c tests/test_suite.c -o tests/test_suite.exe
.\tests\test_suite.exe
```

## 10. File Storage Format

All saves write to a temporary `.tmp` file first and safely replace the original file to prevent corruption:

1. `data/songs.dat` (Binary): 4-byte magic `"MPMS"`, version `int`, song count `int`, `next_id` `int`, followed by raw `Song` structures (`fwrite`/`fread`).
2. `data/playlists.dat` (Text): `PLAYLISTS_V1` header, followed by `PLAYLIST|<id>|<name>`, `SONG|<song_id>`, and `END` blocks.
3. `data/favourites.dat` (Text): `FAVOURITES_V1` header, followed by one Song ID per line.
4. `data/history.dat` (Text): `HISTORY_V1` header, followed by `<song_id>|<timestamp>` lines stored top-to-bottom and pushed back in reverse on load so LIFO order is preserved.

## 11. Sample Data (First Launch)

On genuine first launch (when `data/songs.dat` does not exist), 12 sample songs across Pop, Synth-pop, Rock, Alt-Rock, Indie, Folk, and Electronic genres are loaded along with 2 starter playlists (`Top Hits` and `Chill Vibes`).

## 12. Limitations

- Simulated terminal playback (no actual audio decoding/streaming).
- Single-user local file storage (no multi-user accounts or cloud sync).
- Fixed hash table bucket count (`M = 31`); does not dynamically rehash for very large datasets (100k+ songs).
- Playlist names cannot contain the pipe character (`|`).

## 13. Future Enhancements

- Dynamic hash table resizing / rehashing when load factor exceeds 0.75.
- Merge Sort / Quick Sort for larger libraries (`O(n log n)`).
- Real audio playback integration (e.g., `miniaudio` single-header C library).
- Importing/exporting playlists in `.m3u` format.
- Tag-based smart playlists (e.g., auto-generate playlist by genre or top plays).
