# DSA Viva Preparation Guide
## Music Playlist Management System (C Programming)

This guide gives clear, concise answers for common college viva questions about every data structure and algorithm used in this project.

---

## 1. Singly Linked List — Main Music Library

- **Where implemented:** `include/music_library.h`, `src/music_library.c`
- **Why selected:** A music library grows and shrinks dynamically as songs are added or deleted. Unlike a fixed array, a linked list requires no predefined maximum size and avoids shifting elements on delete.
- **How it works:** Each `SongNode` holds a `Song` struct and a `next` pointer. The `MusicLibrary` struct maintains both `head` and `tail` pointers so appending a new song takes **O(1)** time.
- **Key operations:** Insert at tail `O(1)`, delete by ID `O(n)`, linear traverse & display `O(n)`, update in place `O(1)` average (via Hash Table lookup).
- **Advantage:** Dynamic memory usage and simple pointer structure.
- **Trade-off:** No random access by index; searching by attribute requires linear traversal `O(n)`.

---

## 2. Hash Table with Separate Chaining — Fast Song ID Lookup

- **Where implemented:** `include/hash_table.h`, `src/hash_table.c`
- **Why selected:** Searching a linked list by Song ID repeatedly takes `O(n)`. A Hash Table gives **O(1) average-case** lookup, which is heavily used when resolving playlist songs, favourites, history entries, and queue items.
- **Hash function:** Division method: `h(id) = |id| % 31` (`HASH_TABLE_SIZE = 31`, a prime number to reduce clustering).
- **Collision handling:** **Separate Chaining** — each bucket points to a linked list of `HashNode` entries. For example, Song IDs `1`, `32`, and `63` all map to bucket `1` and are chained together.
- **Synchronization:** Stores a direct pointer `SongNode *song_ref` to the library node (no duplicate `Song` copies). Whenever a song is added or deleted in `music_library.c`, the hash table is updated immediately.
- **Complexity:** Average `O(1)` insert/search/delete; worst case `O(n)` if all keys collide into one bucket.
- **Viva demo tip:** Open `Music Library -> 9. View Hash Table buckets` to visually show bucket chains and collisions!

---

## 3. Doubly Linked List — Playlist Management & Navigation

- **Where implemented:** `include/playlist.h`, `src/playlist.c`
- **Why selected:** Playlists need **bidirectional navigation** (`Next` and `Previous`) and clean deletion of songs from the middle of a playlist.
- **How it works:** Each `PlaylistSongNode` stores `song_id`, `prev`, and `next`. Each `Playlist` stores `head`, `tail`, and `count`.
- **Key operations:** Insert at tail `O(1)`, remove node `O(1)` unlink after finding it, move next (`node->next`) `O(1)`, move previous (`node->prev`) `O(1)`.
- **Advantage:** Direct `O(1)` backward navigation — impossible in a standard singly linked list without rescanning from `head`.

---

## 4. Circular Linked List — Continuous Playback

- **Where implemented:** `include/player.h`, `src/player.c`
- **Why selected:** Continuous playlist looping (`Repeat All`) naturally maps to a circle where the last song points directly back to the first song.
- **How it works:** `CircularList` maintains `head`, `tail`, and `count`, enforcing the invariant **`tail->next == head`** (and for a single song, `head->next == head`).
- **Key operations:** Advance continuously via `current_node = current_node->next` in **O(1)** time with zero special wrap-around index arithmetic.
- **Viva demo tip:** Open `Music Player -> 11. View Circular Playback Ring` to display the ring visually with the wrap-around arrow back to `HEAD`.

---

## 5. Stack (LIFO) — Recently Played History & Undo Delete

- **Where implemented:** `include/history.h`, `src/history.c`
- **Why selected:** "Most recently played" and "Undo last deletion" are classic **Last-In, First-Out (LIFO)** problems.
- **How it works:**
  - `HistoryStack`: Each time a song plays, it is pushed onto `top` with a timestamp. Displaying from `top` downward shows newest tracks first.
  - `UndoStack`: Each deleted `Song` struct is pushed onto `top`, allowing instant restoration via `Pop`.
- **Key operations:** `Push` `O(1)`, `Pop` `O(1)`, `Peek` `O(1)`.

---

## 6. Queue (FIFO) — Upcoming Songs Playback Queue

- **Where implemented:** `include/queue.h`, `src/queue.c`
- **Why selected:** An "Up Next" queue plays songs in the exact order they were requested — classic **First-In, First-Out (FIFO)**.
- **How it works:** Maintains `front` and `rear` pointers. Songs are added at `rear` (`enqueue`) and removed from `front` (`dequeue`) when `Next` is triggered in the player.
- **Key operations:** `Enqueue` `O(1)`, `Dequeue` `O(1)`, `Peek` `O(1)`.

---

## 7. Searching Algorithms

1. **Linear Search (`O(n)`)** — Used for title, artist, album, and genre queries because substring matching cannot use a direct ID hash. Traverses the Singly Linked List from `head` to `NULL` with case-insensitive substring comparison.
2. **Hash-Based Search (`O(1)` avg, `O(n)` worst)** — Used for Song ID lookup. Displays bucket index and exact number of chain probes so the difference from Linear Search is clear during demonstration.

---

## 8. Sorting Algorithms

Sorting operates on a temporary array of `Song *` pointers collected from the Singly Linked List so the original library order is never corrupted.

1. **Bubble Sort** (with early-exit flag) — Used for alphabetical sorting by **Title** and **Artist**.
   - Best: `O(n)` (already sorted), Average/Worst: `O(n^2)`, Space: `O(1)` auxiliary, Stable: Yes.
2. **Insertion Sort** — Used for sorting by **Duration** (ascending) and **Play Count** (descending).
   - Best: `O(n)`, Average/Worst: `O(n^2)`, Space: `O(1)` auxiliary, Stable: Yes.
   - Efficient for small or nearly-sorted playlists.

---

## 9. Common Viva Questions & Short Answers

**Q: Why use both a Singly Linked List and a Hash Table?**
A: The Singly Linked List preserves song insertion order and handles easy sequential traversal/persistence, while the Hash Table indexes those same nodes for `O(1)` average ID lookup without duplicating song data.

**Q: Why is `HASH_TABLE_SIZE` set to 31?**
A: Prime numbers reduce clustering when using the division hash method `key % M`, distributing IDs evenly across buckets. It's also compact enough to demonstrate collisions live in a viva (e.g., ID 1 and ID 32 share bucket 1).

**Q: How do you avoid mixing `scanf()` and `fgets()` bugs?**
A: All user input in `utils.c` uses `fgets()` exclusively. Integers are parsed cleanly with `strtol()` and range-checked afterward. This prevents leftover `\n` characters or infinite loops on non-numeric input.

**Q: How do you prevent file corruption when saving?**
A: Every save writes to a `.tmp` file first, checks `fclose()`, and only then replaces the target `.dat` file.

**Q: Why does a Queue take priority over the playlist when pressing Next?**
A: Just like Spotify/Apple Music, explicitly queued tracks in the "Up Next" FIFO queue play before returning to normal sequential/shuffled playlist playback.

**Q: What happens when a song is deleted from the library?**
A: It is pushed onto the Undo Stack, removed from the Hash Table, unlinked from the Singly Linked List, and automatically purged from all Playlists, Favourites, Queue, and History — and stopped cleanly if currently playing. This prevents dangling pointers or orphan IDs.
