# The Last Train

CS-1002 Programming Fundamentals — Semester Project
Muhammad Ali Imran Shah — 26i0090 — AI-B

A text-based C++ game: rescue the passenger and the cat, repair Lift 2, open the cabinet with code 427,
and board the train before Energy or Time runs out.

## Build

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
```

## Run

Run it from the project folder (the one with `data/` and `out/`):

```bash
./last_train
```

1. Type `N` for a new game (or `R` to resume a saved game).
2. Type a start room, for example `F4-R1`.
3. Enter commands:

| Command | What it does |
|---|---|
| `M 2 1` | Move to Floor 2, Room 1 |
| `I` | Inspect the room (finds clue digits) |
| `C <` | Collect an item (here the Master Key) |
| `U *` | Use an item (here the Fuse) |
| `K 427` | Enter the cabinet code |
| `B` / `O` / `H` | Map / objectives / help |
| `S` / `Q` | Save / save and quit |

Save files go to `out/savegame.txt`. The final report goes to `out/game_summary.txt`.

## Check that the output is the same every time

```bash
./last_train < data/test_win.txt > run1.txt
./last_train < data/test_win.txt > run2.txt
cmp run1.txt run2.txt
```

No output from `cmp` means both runs were identical (on Windows use `fc run1.txt run2.txt`).

## AI use

This project was built from the course skeleton with help from an AI assistant (Claude).
