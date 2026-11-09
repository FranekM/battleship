# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

A terminal battleship-style game in C++17 that draws everything with ANSI escape codes and Unicode box-drawing characters. Each player has three boards (AIR, SEA, UNDER), and ship positions are loaded from text config files.

## Build, run, test

CMake is the only build system. The first configure downloads Catch2 via FetchContent; pass `-DBATTLESHIP_BUILD_TESTS=OFF` to skip it.

```
cmake -B build && cmake --build build
cd build && ./battleship                     # run from build/, see below
ctest --test-dir build                       # all unit tests
./build/tests/battleship_tests "<test name>" # one Catch2 test case
```

New `.cpp` files must be added to `CMakeLists.txt`: game rules and I/O go in the `battleship_core` library, terminal and app code in the `battleship` executable, and tests in `tests/CMakeLists.txt`. Includes are rooted at `src/`, for example `#include "game/Board.h"`. Warnings are `-Wall -Wextra -Wpedantic`, and the build is currently warning-free.

`player1.txt` and `player2.txt` are opened relative to the current working directory, and if they are missing the boards just come up empty, with no error. Their source copies live in `data/` (CRLF line endings), and a post-build step copies them next to the binary, so run the game from the build directory.

## Layout and dependency rule

- `src/game/`: rules and state only. `Types.h` (`Cell`, `Direction`, `ShotResult`, `Layer`), `Ship`, `Board`, `Player`, `FleetValidator`.
- `src/io/`: `FleetConfig`, which loads and saves fleet files.
- `src/render/`: `Screen` (ANSI output), `Views` (free functions that draw ships, boards and players), `Layout.h` (every screen position and size).
- `src/app/`: `Game`, which owns the screen and both players, runs the command loop and has one method per command.

`game/` and `io/` must never include `render/` or `app/`. They make up `battleship_core`, which the tests link on their own.

## Architecture

- **Coordinates:** a `Cell` is `{x, y}`: x is the column and y is the row, both 1-based. Boards are `layout::kBoardRows` × `kBoardCols` (10×10). Each cell is drawn `kCellWidth` (2) characters wide, and `cellToScreen` in `Views.cpp` is the single cell-to-screen conversion.
- **Direction:** `Horizontal` extends right along x, `Vertical` extends down along y. `Ship::lastCell()` and `Ship::occupies()` define a ship's extent, and `Board::fire`, `validateBoard` and `drawShip` all build on them.
- **Shots:** `Board::fire` records every shot. `drawBoard` draws the markers (red block for a hit, cyan shade for a miss). The opponent is drawn with `showShips = false`, so the markers are all the player sees of the opponent's boards.
- **Config format:** headers `AIR:`/`SEA:`/`UNDER:`, then `name x y size HOR|VER` per line. Ship lines before the first header belong to AIR, and blank lines and CRLF are accepted. A malformed line throws `std::runtime_error`, as does a ship that fails validation. `Game::run` catches both and shows them with `showErrorAndExit`.
- **Input:** `Game::ask` redraws the screen, prompts, and reads one word, returning `"q"` on end of input. Board names go through `parseLayer` (case-insensitive) and coordinates through `parseCell` plus `Board::contains`, so user input never reaches `Player::board()` (which uses `map::at`) unchecked.
- **Colours:** `Screen::setColor` always sets both foreground and background. Views reset to `Color::White` after drawing in colour.
