# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

A terminal battleship-style game in C++17 that draws everything with ANSI escape codes and Unicode box-drawing characters. Each player has one board whose size and fleet are set on the command line. Both fleets are placed at random.

## Workflow

The user reviews and commits all changes. Never run `git commit`, `git add` or `git rm`; delete files with plain `rm` and leave changes unstaged.

## Build, run, test

CMake is the only build system. The first configure downloads Catch2 via FetchContent; pass `-DBATTLESHIP_BUILD_TESTS=OFF` to skip it.

```
cmake -B build && cmake --build build
./build/battleship [ROWS COLS] [--boats N] [--subs N] [--cruisers N] [--carriers N] [--seed N]
ctest --test-dir build                       # all unit tests
./build/tests/battleship_tests "<test name>" # one Catch2 test case
```

Use `--seed N` for reproducible ship positions, for example when driving the game in tmux to check the screen. Bad arguments print usage to stderr and exit 2; a fleet that doesn't fit exits 1. Both happen before the screen is touched.

New `.cpp` files must be added to `CMakeLists.txt`: anything without terminal code goes in the `battleship_core` library (game rules, io, option parsing), terminal and app code in the `battleship` executable, and tests in `tests/CMakeLists.txt`. Includes are rooted at `src/`, for example `#include "game/Board.h"`. Warnings are `-Wall -Wextra -Wpedantic`, and the build is warning-free.

## Layout and dependency rule

- `src/game/`: rules and state only. `Types.h` (`Cell`, `Direction`, `ShotResult`), `Ship`, `Board`, `Player` (name + one `Board`), `Fleet` (`ShipType`, `FleetSpec`, `placeFleet`), `FleetValidator`.
- `src/io/`: `FleetConfig`, which loads and saves fleet files (`name x y size HOR|VER` per line).
- `src/render/`: `Screen` (ANSI output), `Views` (`drawBoard`, `drawShip`), `Layout.h` (`Layout::forBoard(rows, cols)` works out every screen position).
- `src/app/`: `Options` (command-line parsing) and `Command` (parsing a prompt line), both in `battleship_core`, and `Game` (owns the screen, the RNG and both players, runs the command loop).

`game/` and `io/` must never include `render/` or `app/`.

`FleetValidator` and `FleetConfig` aren't used by the game right now. They are kept, tested, for future manual ship placement; don't delete them as dead code.

## Architecture

- **Coordinates:** a `Cell` is `{x, y}`: x is the column and y is the row, both 1-based. Board size is 5–26 each way (`kMinBoardSize`/`kMaxBoardSize` in `Options.h`; rows are labelled A–Z). Each cell is drawn `kCellWidth` (2) characters wide, and `cellToScreen` in `Views.cpp` is the single cell-to-screen conversion. Past 10 columns, the column numbers are written vertically (`columnNumberLines`), which adds a line to the board's height.
- **Direction:** `Horizontal` extends right along x, `Vertical` extends down along y. `Ship::lastCell()`, `occupies()` and `overlaps()` define a ship's extent; `Board::canPlace`, `Board::fire`, `validateBoard` and `drawShip` build on them.
- **Placement:** `placeFleet` places ships longest first. For each ship it lists every position where `Board::canPlace` holds and picks one with the RNG, starting over (up to 100 tries) if a ship has nowhere to go. Ship names are type + number (`carrier1`, `boat2`). `Game` seeds one `std::mt19937` from `--seed` or `std::random_device`, and it's declared before the players because their construction uses it.
- **Shots:** `Board::fire` records every shot and `drawBoard` draws the markers (red block for a hit, cyan shade for a miss). The opponent is drawn with `showShips = false`, so the markers are all the player sees of the opponent's board.
- **Input:** one prompt, `cmd:`. `Game::ask` redraws the screen, prompts and reads a whole line, returning `nullopt` at end of input (which quits). `parseCommand` turns the line into a `Command`:
  - a cell like `A10`, `e5` or `C 7` → `Fire` (format only)
  - `/exit`, `/quit`, `/q` → `Exit`
  - any other `/…` → `Unknown`
  - blank → `Empty`
  - anything else → `Invalid`

  Every non-shot command must start with `/`; add new ones in `parseCommand` and the `switch` in `Game::run`. `Game::fireAt` checks `Board::contains` before `Board::fire`. Results and input errors go in `status_`, which `redraw()` shows above the prompt; there's no confirm step.
- **Errors:** startup errors (bad arguments, a fleet that doesn't fit) go to stderr before the screen is used. Anything thrown inside the command loop is shown in the red error box by `showErrorAndExit`, which waits for `q` and exits with code 1. There's no command to open the box on purpose.
- **Colours:** `Screen::setColor` always sets both foreground and background. Views reset to `Color::White` after drawing in colour.
