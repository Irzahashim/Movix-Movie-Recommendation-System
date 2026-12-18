# 🎬 Movix — Movie Search & Recommendation Engine

**Movix** is a desktop movie search and recommendation application built in **C++17** using the **Windows GDI API**—with **zero STL containers** and **zero external GUI libraries**. Every single data structure powering the application was implemented from scratch.

Developed as our 3rd-Semester **Data Structures & Algorithms (DSA)** project at **COMSATS University Islamabad, Lahore Campus**.

---

## ✨ Features

* **Real-Time Search & Autocomplete:** Instant prefix-based suggestions as you type.
* **Fuzzy Spell-Check ("Did you mean?"):** Suggests close title matches when a movie name is misspelled.
* **Smart Recommendations:** Suggests 6 related movies ranked by shared genres and ratings.
* **Interactive Movie Profiles:** View ratings, global rank, cast, crew, streaming info, and click any actor to explore their other films.
* **Watch Next Queue & Browser History:** Add movies to a FIFO watch queue and navigate backward/forward through viewed movies like a web browser.
* **A–Z Directory & Hierarchical Browse:** Explore movies alphabetically or drill down through expandable genre families.
* **"Help Me Choose" Wizard:** An interactive Yes/No decision tree that narrows down your mood to a recommended genre.
* **User Reviews & Live Persistence:** Rate movies (1–5 stars), leave comments, and add/edit movies directly into `movies.txt` and `reviews.txt`.
* **Built-In Developer View:** Inspect live tree heights, traversals (`Preorder`, `Inorder`, `Postorder`, `Level-order`), and run a real-time **BST vs. AVL worst-case benchmark**.

---
## 📸 Screenshots

| Home & Live Autocomplete (BST) | Movie Profile & Recommendations (Max-Heap) |
| :---: | :---: |
| ![Home Page](<Screenshot (1091).png>) | ![Movie Page](<Screenshot (1092).png>) |

### Developer View (Live Data Structures & BST vs. AVL Benchmark)
![Developer View](<Screenshot (1093).png>)


## 🧠 Data Structures & Algorithms Architecture

Every UI feature maps directly to a custom-built data structure:

| Data Structure / Algorithm | Implementation File | Role in Movix |
| :--- | :--- | :--- |
| **Doubly Linked List (`List<T>`)** | `Engine.h` | Custom replacement for `std::vector` with cursor caching for fast sequential access. |
| **Binary Search Tree (BST)** | `Member2.h` | Indexes movie titles for exact search, prefix autocomplete, A–Z listing, and 4 tree traversals. |
| **Queue (`Queue<T>`)** | `Member2.h` | Powers the FIFO **Watch Next** list, startup file ingestion, and BST level-order traversal. |
| **AVL Tree** | `Member1.h` | Self-balancing index for genres and cast members (`LL`, `RR`, `LR`, `RL` rotations) guaranteeing \(O(\log n)\) lookups. |
| **Singly Linked List** | `Member1.h` | Stores dynamically growing lists of movie IDs under each genre and actor node. |
| **Max-Heap (`heapTopK`)** | `Member3.h` | Extracts top-K results in \(O(n + k \log n)\) for Trending, Top Rated, Recommendations, and Top Picks. |
| **Levenshtein Edit Distance** | `Member3.h` | Space-optimized 2-row Dynamic Programming algorithm powering **"Did you mean?"** spell correction. |
| **General Tree** | `Member3.h` | Multi-way tree powering the collapsible **Browse** hierarchy (`Movix → Family → Genre → Top Movies`). |
| **Stack (`Stack`)** | `Member4.h` | Two stacks power browser-style **Back / Forward** navigation, Recent chips, and Decision Tree **Undo**. |
| **Review Linked List** | `Member4.h` | Stores per-movie user reviews and computes live average star ratings. |
| **Decision Tree** | `Member4.h` | Binary question tree guiding users to a tailored genre recommendation. |

---

## 🛠️ How to Build & Run (Windows)

### Prerequisites
* Windows OS (uses native `windows.h` and `gdi32`)
* A C++17 compiler (e.g., **MinGW / g++** or **Code::Blocks**)

### Compile via Terminal (`g++`)
Ensure `main.cpp`, all `.h` files, and `movies.txt` are in the same directory, then run:

```bash
g++ -std=c++17 -O2 main.cpp -o Movix.exe -mwindows -lgdi32 -static
./Movix.exe
```

### Run in Code::Blocks
1. Open `main.cpp` (do **not** compile the `.h` files separately).
2. Go to **Settings → Compiler → Compiler settings** and enable `-std=c++17`.
3. Go to **Settings → Compiler → Linker settings → Other linker options** and add:
   ```text
   -mwindows -lgdi32 -static
   ```
4. Press **F9** to build and run.

---

## 👥 Team & Contributions

* **Irza Hashim** (`Member2.h`) — Binary Search Tree (Search, Prefix Autocomplete, Traversals) & Queue (Watch Next, File Loading)
* **Maria Mirza** (`Member1.h`) — AVL Tree (Genre & Cast Indexing, Rotations) & Singly Linked List
* **Eman** (`Member3.h`) — Max-Heap (`heapTopK`), Levenshtein Edit Distance (DP), & General Tree
* **Aeman Fatima** (`Member4.h`) — Stack (Back/Forward History, Undo), Review Linked List, & Decision Tree

*Supervised by **Prof. Abdul Karim Shahid** — COMSATS University Islamabad, Lahore Campus.*

