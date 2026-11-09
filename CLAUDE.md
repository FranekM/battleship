# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

A terminal battleship-style game in C++14 that draws everything with ANSI escape codes and Unicode box-drawing characters. Each player has three boards (AIR, SEA, UNDER), and ship positions are loaded from text config files. There are no tests and no linter.

## Build & run

CMake is the only build system. Target `projekt`:

```
cmake -B build && cmake --build build
cd build && ./projekt
```

New `.cpp` files must be added to `add_executable` in `CMakeLists.txt`. Includes are rooted at `src/`, for example `#include "game/Board.h"`.

`player1.txt` and `player2.txt` are opened relative to the current working directory, and if they are missing the boards just come up empty, with no error. Their source copies live in `data/`, and a post-build step copies them next to the binary, so run the game from the build directory.

## Layout

- `src/game/`: `Board`, `Ship`, `Group`. These are meant to hold game rules and state, but they still inherit `Drawable` and draw themselves.
- `src/render/`: `GraphicsContext`, `BasicASCII`, `Drawable`, `Pixel`, `Matrix`.
- `src/main.cpp`: the game loop, commands, config I/O and validation, all in one file for now.
- `data/`: the fleet config files.

Planned next steps: split `main.cpp` into `src/app/` (`Game`, `Commands`) and `src/io/` (`FleetConfig`), move drawing out of `game/` into `render/views/` so that `game/` never includes `render/`, and add `tests/` (Catch2 or GoogleTest via FetchContent).

Interactive commands at the `cmd:` prompt:
- `fire`: prompts for a board name (`AIR`/`SEA`/`UNDER`), a row letter and a column number, then fires at the opponent's board
- `out`: saves both players' ship positions to the filenames you enter
- `err`: shows the error screen
- `q`: quits

## Architecture

- **Rendering is split into a graphics context and drawables.** `GraphicsContext` is an almost empty base class. `BasicASCII` is the only implementation; it writes escape sequences straight to `cout` using the `MOV`/`COL`/`CLS` macros and the colour/glyph `#define`s in `BasicASCII.h`. `Drawable` subclasses (`Board`, `Group`, `Ship`) take a `GraphicsContext*` in `draw()` and immediately `dynamic_cast` it to `BasicASCII*`, so in practice they are tied to `BasicASCII`.
- **Object hierarchy:** a `Group` (one per player: "PLAYER" or "OPPONENT") holds a `map<string, Board*>` keyed by `"AIR"`/`"SEA"`/`"UNDER"`. Each `Board` holds a `vector<Ship*>`. `Group::draw` only draws the outer frame, so `redrawAll()` in `main.cpp` walks boards and ships itself. On every redraw it calls `ship->setBoardXY(...)` so each ship knows its board's screen origin.
- **Coordinates:** a ship's `x`/`y` are logical board cells. Screen position is computed in `Ship::draw` as `boardX + x*2 + 1, boardY + y`, since each cell is two characters wide. `MOV(x, y)` takes (column, row). Note that `BasicASCII::fillMatrix` and `fillRect` add the matrix *row* index to the screen x.
- **Ship sprites:** each ship has a `Matrix` of `Pixel`s (glyph plus foreground and background colour). The sprite is built in `operator>>` when a ship is parsed: a `HOR` ship gets a `Matrix(2, size)` and a `VER` ship gets a `Matrix(size*2, 1)`.
- **Config format** (`player*.txt`): section headers `AIR:`, `SEA:` and `UNDER:`, then one ship per line in the form `name x y size HOR|VER`. Ships are read with `Ship`'s friend `operator>>` and written with `operator<<` (used by `out`). A line before the first header is treated as AIR.
- **Validation:** `verifyGroup()` in `main.cpp` checks ship bounds at startup and throws a `std::string`. The caught string is passed to `errorScreen()`, which waits for `q` and then calls `exit()`.
- `HIT`/`MISSED`/`SUNK` are defined in `Board.h`, and `HOR`/`VER` in `Ship.h`. `Board::fire` hit detection is incomplete and inconsistent with how ship extents are computed elsewhere, so check it before building on it.
- All objects are heap-allocated with raw `new` and never freed. Headers use `using namespace std;`.
