# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

A terminal battleship-style game in C++17 that draws everything with ANSI escape codes and Unicode box-drawing characters. You play a turn-based match against a computer opponent (easy, normal or hard). Each player has one board whose size and fleet are set on the command line. Both fleets are placed at random.

Online play with friends is planned, in phases. Phase 1 (the match and the AI) and phase 2 (a `Session` interface between the UI and the opponent) are done. Phase 3 is next: `HostSession` and `RemoteSession` over WebSocket (IXWebSocket and nlohmann/json via FetchContent, optional OpenSSL for `wss://`), started with `--host [PORT]` / `--join URL`. The host is authoritative and only ever sends shot results, never the opponent's ships.

## Workflow

The user reviews and commits all changes. Never run `git commit`, `git add` or `git rm`; delete files with plain `rm` and leave changes unstaged.

## Build, run, test

CMake is the only build system. The first configure downloads Catch2 via FetchContent; pass `-DBATTLESHIP_BUILD_TESTS=OFF` to skip it.

```
cmake -B build && cmake --build build
./build/battleship [ROWS COLS] [--boats N] [--subs N] [--cruisers N] [--carriers N] [--ai easy|normal|hard] [--seed N]
ctest --test-dir build                       # all unit tests (a few seconds; the AI benchmark plays 600 games)
./build/tests/battleship_tests "<test name>" # one Catch2 test case
```

`--seed N` makes ship placement and the AI's shots reproducible, which is useful when driving the game in tmux to check the screen. The AI pauses 0.7 s before each shot only when stdin is a terminal, so piped input (`printf 'A1\nA2\n/exit\n' | ./build/battleship`) runs at full speed. Bad arguments print usage to stderr and exit 2; a fleet that doesn't fit exits 1. Both happen before the screen is touched.

New `.cpp` files must be added to `CMakeLists.txt`: anything without terminal code goes in the `battleship_core` library (game rules, AI, io, option and command parsing), terminal and app code in the `battleship` executable, and tests in `tests/CMakeLists.txt`. Includes are rooted at `src/`, for example `#include "game/Board.h"`. Warnings are `-Wall -Wextra -Wpedantic`, and the build is warning-free.

## Layout and dependency rule

- `src/game/`: rules and state only.
  - `Types.h` (`Cell`, `Direction`, `ShotResult`), `Ship`, `Board`, `Player` (name + one `Board`)
  - `Match` (two seats, turns, `ShotOutcome`, winner)
  - `TrackingGrid` (one player's knowledge of the opponent's board)
  - `Fleet` (`ShipType`, `FleetSpec`, `placeFleet`), `FleetValidator`
- `src/ai/`: `ShotStrategy` (the interface, `Difficulty`, `makeStrategy`, shared helpers) and one class per level: `RandomStrategy` (easy), `HuntTargetStrategy` (normal), `ProbabilityStrategy` (hard).
- `src/io/`: `FleetConfig`, which loads and saves fleet files (`name x y size HOR|VER` per line).
- `src/render/`: `Screen` (ANSI output), `Views` (`drawBoard`, `drawTrackingGrid`), `Layout.h` (`Layout::forBoard(rows, cols)` works out every screen position).
- `src/app/`:
  - in `battleship_core`: `Options` (command-line parsing), `Command` (parsing a prompt line), `Session.h` (the interface between the UI and a match) and `LocalSession` (a match against the AI in this process: owns the RNG, the `Match`, both `TrackingGrid`s and the AI)
  - in the executable: `Game` (the terminal UI over a `Session`) and `main.cpp` (which picks and builds the session)

`game/`, `ai/` and `io/` must never include `render/` or `app/`.

`FleetValidator` and `FleetConfig` aren't used by the game right now. They are kept, tested, for future manual ship placement; don't delete them as dead code.

## Architecture

- **Coordinates:** a `Cell` is `{x, y}`: x is the column and y is the row, both 1-based. Board size is 5–26 each way (`kMinBoardSize`/`kMaxBoardSize` in `Options.h`; rows are labelled A–Z). Each cell is drawn `kCellWidth` (2) characters wide, and `cellToScreen` in `Views.cpp` is the single cell-to-screen conversion. Past 10 columns, the column numbers are written vertically (`columnNumberLines`), which adds a line to the board's height.
- **Direction:** `Horizontal` extends right along x, `Vertical` extends down along y. `Ship::lastCell()`, `cells()`, `occupies()` and `overlaps()` define a ship's extent; `Board::canPlace`, `Board::isSunk`, `validateBoard` and the views build on them.
- **Session:** `Game` knows nothing about the opponent and talks only to `Session`.
  - On your turn it checks the cell against `opponentGrid()` and calls `fire()`.
  - Results come back as `SessionEvent`s (`ShotResolved`, `GameOver`, `OpponentLeft`, `Error`). `Game::run` drains them with `pollEvent()`, and while `!myTurn() && !over()` it shows "Opponent's turn..." and blocks on `waitForEvent()`.
  - `LocalSession` queues your shot's events in `fire()` and computes the AI's shot lazily in `waitForEvent()`, after `thinkTime`. `main.cpp` sets that to 700 ms on a terminal and 0 when input is piped.
  - `revealedOpponentBoard()` returns the real opponent board after the game ends, or `nullptr` if the session can't know it (a future network client).
  - A new kind of opponent is a new `Session` implementation; `Game` shouldn't need changes.
- **Match:** seat 0 is you and seat 1 is the AI (`LocalSession::kYou`/`kAi`), and you fire first. `Match::fire(seat, cell)` is the only way to shoot. It rejects shots out of turn, off the board, repeated or after the game is over (`std::invalid_argument`). It passes the turn after every shot and returns a `ShotOutcome`, whose `sunk` holds the whole `Ship` so its cells can be revealed. `Board::fire` itself doesn't reject repeats.
- **Knowledge, not boards:** each side has a `TrackingGrid` fed only with its own `ShotOutcome`s. The opponent's board is drawn from your grid (`drawTrackingGrid`), and an AI decides only from its grid, so neither ever reads the hidden `Board`. Online play depends on this, because a client will never receive the opponent's ships. The real opponent board is drawn only after the game ends (`drawBoard`, revealing ships).
- **AI:** `ShotStrategy::nextShot(const TrackingGrid &, std::mt19937 &)` must return an untried cell. A future LLM opponent is meant to be another implementation of this interface. `StrategyTest` checks that no level repeats a cell, that every level finishes, and that the average number of shots is ordered hard < normal < easy (currently about 47 / 51 / 95 on 10×10).
- **Placement:** `placeFleet` places ships longest first. For each ship it lists every position where `Board::canPlace` holds and picks one with the RNG, starting over (up to 100 tries) if a ship has nowhere to go. Ship names are type + number (`carrier1`, `boat2`). `LocalSession` seeds one `std::mt19937` from `--seed` or `std::random_device`. It's declared before `match_` because placing the fleets uses it, and the AI then draws its shots from it too.
- **Input:** one prompt. `Game::ask` redraws the screen, prompts and reads a whole line, returning `nullopt` at end of input (which quits). `parseCommand` turns the line into a `Command`:
  - a cell like `A10`, `e5` or `C 7` → `Fire` (format only)
  - `/exit`, `/quit`, `/q` → `Exit`
  - any other `/…` → `Unknown`
  - blank → `Empty`
  - anything else → `Invalid`

  Every non-shot command must start with `/`; add new ones in `parseCommand` and the `switch` in `Game::run`. `Game::yourShot` checks bounds and repeats against `opponentGrid()`, then calls `Session::fire`. `Game::apply` turns each event into `status_` ("You: C4 HIT    Opponent: D7 MISS"), which `redraw()` shows above the prompt. After the game ends, the prompt changes to "You win!/You lose./Game over. Type /exit:" and shots are refused.
- **Errors:** startup errors (bad arguments, a fleet that doesn't fit) go to stderr before the screen is used. Anything thrown inside the loop is shown in the red error box by `showErrorAndExit`, which waits for `q` and exits with code 1.
- **Colours:** ships green, sunk ships magenta, hits red, misses a cyan light shade. `Screen::setColor` always sets both foreground and background, and views reset to `Color::White` after drawing in colour.
