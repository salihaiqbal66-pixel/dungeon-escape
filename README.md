# Dungeon Escape

A turn-based console roguelike written in **C++11** for the Data Structures and Algorithms (DSA) Lab final project. Every game system runs on a data structure built from scratch: **no STL containers** are used.

You explore a randomly generated maze, find a key, fight monsters, and escape through the locked exit. Clear 5 levels to win.

```
===  DUNGEON ESCAPE ===   Level 1/5   Score: 0   Moves: 0
HP: 100/100   Attack: 10   Undo: 3   Hints: 3   Enemies: 3
Inventory: (empty)

###############################
#@......#.........#X....#....M#
#######.###.###.#.###.#.#####.#
#.....#...#.#...#.....#.s...#.#
#.#.#.###p#.#.#############.#p#
#.....#.....#..K..#...#...#...#
...
###############################

@ you   M monster   K key   X exit(needs key)   p potion   s sword   b bomb   * hint
Commands: w/a/s/d move | u undo | h hint | i inventory | q quit
```

---

## Table of contents

1. [Features](#features)
2. [How to play](#how-to-play)
3. [Data structures](#data-structures)
4. [Algorithms](#algorithms)
5. [Complexity](#complexity)
6. [Build and run](#build-and-run)
7. [Project structure](#project-structure)
8. [Testing](#testing)
9. [Persistent high scores](#persistent-high-scores)
10. [Future improvements](#future-improvements)

---

## Features

- **Random maze** every game, generated with depth-first search.
- **Smart monsters** that chase you along the shortest path (breadth-first search).
- **Hint system** that draws the shortest path to the key, or to the exit once you hold the key.
- **Undo** your last move (3 per level).
- **Inventory** with potions, a sword, and bombs.
- **Five levels** with more and tougher monsters each time.
- **Leaderboard** that is saved to a file and reloaded on the next run.

## How to play

**Goal:** on each level, pick up the key `K`, then walk into the exit `X`. Clear all 5 levels to win. You die if your HP reaches 0.

Type a command and press **Enter**.

| Command | Action |
| --- | --- |
| `w` `a` `s` `d` | Move up, left, down, right |
| Walk into `M` | Attack the monster |
| `h` | Hint: mark the shortest path to your goal with `*` (3 per level, costs no turn) |
| `u` | Undo your last move (3 per level) |
| `i`, then a number | Use an item from your inventory |
| `q` | Quit and save your score |

**Map symbols**

| Symbol | Meaning |
| --- | --- |
| `@` | You |
| `M` | Monster |
| `K` | Key (needed to open the exit) |
| `X` | Exit |
| `p` | Potion: heals 30 HP (up to 100) |
| `s` | Sword: attack +5 |
| `b` | Bomb: 30 damage to every monster within 3 cells |
| `*` | Hint path |

**Scoring:** potion, sword, or bomb pickup +10, key +20, each kill +50, clearing a level +100 x the level number.

**Difficulty:** each level has `2 + level` monsters (maximum 9). Monster health is `15 + 5 x level` and damage per hit is `4 + level`. A monster within 12 steps chases you and hits you every turn it is next to you. Clearing a level heals 20 HP.

## Data structures

All five are implemented by hand in `dungeon_escape.cpp`.

| Structure | Class | Used for |
| --- | --- | --- |
| Stack | `Stack<T>` | Maze generation (DFS backtracking) and the undo history |
| Queue | `Queue<T>` | Breadth-first search for monster movement and hints |
| Singly linked list | `LinkedList<T>` | Player inventory and the active monster list |
| Binary search tree | `ScoreBST` | Leaderboard, ordered by score |
| 2D grid as a graph | `char grid[H][W]` | The dungeon; each open cell connects to up to four neighbors |

`Stack`, `Queue`, and `LinkedList` are templates with linked nodes. Destructors free every node, and copying is disabled with `= delete` to prevent double frees.

## Algorithms

**Maze generation (DFS with a stack).** Start at one cell and push it. Repeatedly pick a random unvisited cell two steps away, open the wall between, and push it. When there is none, pop to backtrack. A few extra walls are opened to create loops. The exit is placed at the farthest *dead end* (found by BFS), so the locked exit can never cut the key off from the player.

**Monster movement and hints (BFS with a queue).** One BFS from the player writes a distance on every cell. Each monster steps to a neighbor with a smaller distance. The hint runs the same BFS and follows parent links from the key (or exit) back to the player.

**Undo (stack).** Every move pushes the old position. Pressing `u` pops it. Items you picked up stay picked up.

**Leaderboard (BST).** Lower scores go left, equal or higher go right. A reverse in-order traversal prints the scores highest first, with no sorting step. The file is written in pre-order, so loading it rebuilds the same tree shape.

## Complexity

N is the number of grid cells (31 x 15 = 465), m the number of monsters (at most 9), k the inventory size, n the number of saved scores, and h the tree height.

| Operation | Time |
| --- | --- |
| Stack push, pop, peek | O(1) |
| Queue enqueue, dequeue | O(1) |
| List pushBack | O(1) |
| List nodeAt, removeNode | O(k) |
| Maze generation (DFS) | O(N) |
| BFS (monsters, hint) | O(N) |
| Monster turn | O(N + m^2) |
| BST insert | O(log n) average, O(n) worst case |
| Save scores | O(n) |
| Load scores | O(n x h) |

## Build and run

You need a C++11 compiler such as `g++`.

```bash
g++ -std=c++11 -o dungeon dungeon_escape.cpp
./dungeon
```

- **Windows (MinGW):** run `dungeon.exe` instead of `./dungeon`.
- **IDE (Code::Blocks, Dev-C++):** open `dungeon_escape.cpp` and press Build and Run.
- **No compiler?** Paste the code into an online compiler such as onlinegdb.com. The screen will not clear between turns, but the game works.

At the menu, type `1` to play, `2` for the leaderboard, `3` for instructions, or `4` to exit.

## Project structure

```
.
├── dungeon_escape.cpp   # the complete game
├── README.md            # this file
└── scores.txt           # created after the first finished game
```

Inside `dungeon_escape.cpp`:

1. `Stack<T>`, `Queue<T>`, `LinkedList<T>`: generic containers
2. `ScoreBST`: leaderboard tree with `save` and `load`
3. `Game`: maze, player, monsters, items, hint, undo, combat, turn loop
4. `main`: menu and score entry

## Testing

The game was compiled with `-Wall -Wextra` and run under AddressSanitizer and UndefinedBehaviorSanitizer.

- **Random input:** scripted games of 1,500 to 3,000 random commands ran with no crashes or memory errors.
- **Full playthroughs:** a script that reads the screen, runs its own BFS, and walks to the key and exit played 27 games in total.
- **Bug found and fixed:** in 5 of 13 early runs the script hit its step limit. The exit sat in the bottom-right corner, which could land in a corridor and wall the key off. The exit now goes to the farthest dead end. After the fix, 14 of 14 scripted games finished.
- **Difficulty:** the script never dodges monsters. It escaped in 3 of those 14 games, so the game is fairly hard.

All testing was scripted on Linux; the game has not been tested for long hand-played sessions or on Windows.

## Persistent high scores

When a game ends (win, death, or `q`), you enter a one-word name (cut to 12 characters). Your score is inserted into the BST and the tree is written to `scores.txt`, one `name score` pair per line. On startup the game reads `scores.txt` and rebuilds the tree, so scores survive restarts.

- `scores.txt` is created in the folder you run the game from. In some IDEs this is not the folder that holds the source file.
- Delete `scores.txt` to reset the leaderboard.

## Future improvements

- Hash table for item and monster stats by name
- Max heap to order monster turns by speed
- Circular queue for a rolling message log
- AVL tree for the leaderboard, so insertion stays O(log n) on sorted input
- A* search for smarter monsters
- Keep only each player's best score

## Author

[Your name] · [Roll no.] · [Section]
DSA Lab Final Project
