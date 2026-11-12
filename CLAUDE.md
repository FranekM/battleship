# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

A terminal battleship-style game in C++17 that draws everything with ANSI escape codes and Unicode box-drawing characters. You play a turn-based match against a computer opponent (easy, normal or hard), against a friend over WebSocket (`--host` / `--join`), or against Claude Code through the `battleship-mcp` MCP server (Claude joins your hosted game as the guest). Each player has one board whose size and fleet are set on the command line. Both fleets are placed at random.

Possible next steps (not started): an LLM opponent as another `ShotStrategy`; reading keyboard and network together (`poll()`), so `/exit` works while waiting for the opponent and a vanished opponent is noticed without waiting for input; manual ship placement (see `FleetValidator`/`FleetConfig`).

## Workflow

The user reviews and commits all changes. Never run `git commit`, `git add` or `git rm`; delete files with plain `rm` and leave changes unstaged.

## Build, run, test

CMake is the only build system. The first configure downloads IXWebSocket (v11.4.5) and nlohmann/json (v3.11.3), plus Catch2 for the tests, via FetchContent; pass `-DBATTLESHIP_BUILD_TESTS=OFF` to skip the tests. TLS, which `wss://` needs, is on only if `find_package(OpenSSL)` succeeds; CMake prints `battleship: OpenSSL found/not found`, and `IXWEBSOCKET_USE_TLS` is defined accordingly. Changing that needs a fresh `build/` (the `USE_TLS` cache entry). zlib compression is off. IXWebSocket builds with `-w`; its warnings aren't ours.

```
cmake -B build && cmake --build build
./build/battleship [ROWS COLS] [--boats N] [--subs N] [--cruisers N] [--carriers N] [--ai easy|normal|hard] [--seed N]
./build/battleship [ROWS COLS] [fleet options] [--seed N] --host [--port N] [--bind ADDR] [--name NAME]
./build/battleship --join ws://HOST:PORT/JOINCODE [--name NAME]
ctest --test-dir build                       # all tests (a few seconds; the AI benchmark plays 600 games)
ctest --test-dir build -L game               # one module: game, ai, io, app, net or mcp
./build/tests/game/battleship_game_tests "<test name>"   # one Catch2 test case
```

`--seed N` makes ship placement and the AI's shots reproducible (never the host's join code), which is useful when driving the game in tmux to check the screen. The AI pauses 0.7 s before each shot only when stdin is a terminal, so piped input (`printf 'A1\nA2\n/exit\n' | ./build/battleship`) runs at full speed. Bad arguments print usage to stderr and exit 2; a fleet that doesn't fit exits 1. Both happen before the screen is touched, as do network start-up errors (port in use, nobody hosting, refused, `wss://` without TLS), which also exit 1.

To try online play by hand, run host and guest in two tmux sessions on localhost (`--host --port 7790`, then `--join ws://127.0.0.1:7790/<code>` with the join code the host prints). `tests/support/NetTestSupport.h` has `RawClient` and `FakeHost` for playing a hostile guest or host. When scripting tmux, send cells with `tmux send-keys -l` (literal): without `-l`, `F1`–`F10` are sent as function keys.

New `.cpp` files must be added to `CMakeLists.txt`: anything without terminal or socket code goes in the `battleship_core` library (game rules, AI, io, protocol, option and command parsing, `LocalSession`), code that uses IXWebSocket in `battleship_net`, terminal and app code in the `battleship` executable, and tests as described below. Includes are rooted at `src/`, for example `#include "game/Board.h"`. Warnings are `-Wall -Wextra -Wpedantic`, and the build is warning-free.

## Tests

`tests/` mirrors `src/`: a test for `src/<module>/Foo` is `tests/<module>/FooTest.cpp`, listed in `tests/<module>/CMakeLists.txt`.
- **One executable per module:** `battleship_<module>_tests`, created by `battleship_add_tests()` in `tests/CMakeLists.txt`.
  - Each links only what its module needs: `game`, `ai`, `io` and `app` link `battleship_core` only, so a test that drags in network code won't link.
  - `net` links `battleship_net`, IXWebSocket and `net_test_support`, and has a 60 s timeout per test.
  - Test cases get the module as their ctest label.
- **Shared helpers live in `tests/support/`:**
  - `TestSupport.h` (header-only): `test::firstUntried`, and `test::outcomeOfShot`, the outcome a `Match` would report.
  - `NetTestSupport.{h,cpp}`: `startHost`, `joinHost`, `connectPair`, `RawClient`, `FakeHost`, `kWelcome`, `hostShot`.
  - Helpers used by one file only stay in that file's anonymous namespace.
- **Network tests:**
  - `NetworkGameTest`: normal play and disconnects
  - `HostSessionTest`: who may join, and misbehaving guests
  - `RemoteSessionTest`: a hostile host

## Layout and dependency rule

- `src/game/`: rules and state only.
  - `Types.h` (`Cell`, `Direction`, `ShotResult`), `Ship`, `Board`, `Player` (name + one `Board`)
  - `Match` (two seats, turns, `ShotOutcome`, winner)
  - `TrackingGrid` (one player's knowledge of the opponent's board)
  - `Fleet` (`ShipType`, `FleetSpec`, `placeFleet`), `FleetValidator`
- `src/ai/`: `ShotStrategy` (the interface, `Difficulty`, `makeStrategy`, shared helpers) and one class per level: `RandomStrategy` (easy), `HuntTargetStrategy` (normal), `ProbabilityStrategy` (hard).
- `src/io/`: `FleetConfig`, which loads and saves fleet files (`name x y size HOR|VER` per line).
- `src/net/`: `Protocol` (message structs and JSON encode/decode) and `SafeText` (cleaning network strings), both in `battleship_core`, `EventQueue.h` (bounded thread-safe queue), and in `battleship_net`: `HostSession` and `RemoteSession`. Only the `.cpp` files include IXWebSocket headers; the headers forward-declare `ix::` types.
- `src/mcp/`: the `battleship-mcp` MCP server, in the `battleship_mcp` library (no sockets; tests drive it with a `LocalSession`) plus `main.cpp` (stdio loop, real `RemoteSession`).
  - `McpServer`: JSON-RPC 2.0, one message per line.
  - `GameTools`: the five tools.
  - `TextView`: one-character-per-cell text boards for the model.
- `src/render/`: `Screen` (ANSI output), `Views` (`drawBoard`, `drawTrackingGrid`), `Layout.h` (`Layout::forBoard(rows, cols)` works out every screen position).
- `src/app/`:
  - in `battleship_core`: `Options` (command-line parsing), `Command` (parsing a prompt line), `Session.h` (the interface between the UI and a match) and `LocalSession` (a match against the AI in this process: owns the RNG, the `Match`, both `TrackingGrid`s and the AI)
  - in the executable: `Game` (the terminal UI over a `Session`) and `main.cpp` (which picks and builds the session for `--host`/`--join`/local, and prints the host's join code)

`game/`, `ai/` and `io/` must never include `render/`, `app/` or `net/`.

`FleetValidator` and `FleetConfig` aren't used by the game right now. They are kept, tested, for future manual ship placement; don't delete them as dead code.

## Architecture

- **Coordinates:** a `Cell` is `{x, y}`: x is the column and y is the row, both 1-based. Board size is 5–26 each way (`kMinBoardSize`/`kMaxBoardSize` in `Options.h`; rows are labelled A–Z). Each cell is drawn `kCellWidth` (2) characters wide, and `cellToScreen` in `Views.cpp` is the single cell-to-screen conversion. Past 10 columns, the column numbers are written vertically (`columnNumberLines`), which adds a line to the board's height.
- **Direction:** `Horizontal` extends right along x, `Vertical` extends down along y. `Ship::lastCell()`, `cells()`, `occupies()` and `overlaps()` define a ship's extent; `Board::canPlace`, `Board::isSunk`, `validateBoard` and the views build on them.
- **Session:** `Game` knows nothing about the opponent and talks only to `Session`.
  - On your turn it checks the cell against `opponentGrid()` and calls `fire()`.
  - Results come back as `SessionEvent`s (`ShotResolved`, `GameOver`, `OpponentLeft`, `Error`). `Game::run` drains them with `pollEvent()`, and while `!myTurn() && !over()` it shows "Opponent's turn..." and blocks on `waitForEvent()`.
  - `LocalSession` queues your shot's events in `fire()` and computes the AI's shot lazily in `waitForEvent()`, after `thinkTime`. `main.cpp` sets that to 700 ms on a terminal and 0 when input is piped.
  - `revealedOpponentBoard()` returns the real opponent board after the game ends, or `nullptr` if the session can't know it (`RemoteSession`).
  - A new kind of opponent is a new `Session` implementation; `Game` shouldn't need changes.
- **Online play:** the host is authoritative.
  - `HostSession` owns the `Match`, places both fleets with `makeRandomMatch`, flips a coin for the first turn, and plays seat 1 from the guest's `fire` messages. It checks them with `Match::fire`, and a refusal goes back as an `error` message rather than an exception.
  - `RemoteSession` sends `hello`, gets `welcome` (board size, fleet lengths, its own ships, whose turn), then sends `fire` and mirrors `shot` results into its own `Board` and `TrackingGrid`. The guest never receives the host's ships, only sunk ones inside `shot.sunk`.
  - Turn and winner aren't sent: the turn passes after every `shot`, and `gameOver` in a shot means the shooter won.
  - Protocol v1 is in `net/Protocol.h`. Bump `kVersion` on any incompatible change; both sides refuse a mismatch with a clear message.
  - **Threads:** IXWebSocket calls back on its own threads. The callbacks only keep the connection list and push raw messages into an `EventQueue`; decoding, the `Match` and the session state are touched on the game thread only.
    - In `HostSession`, `connectionsMutex_` guards `connections_` and `guestId_`. The game thread holds it while calling a socket (`send`, `sendTo`, `refuse`), which keeps the socket alive, because its Close callback must take the same lock before IXWebSocket destroys it.
    - Callbacks never call a socket while holding the lock. `started_` and `RemoteSession::overflowed_` are atomic.
  - A disconnect or `bye` becomes `OpponentLeft`, which ends the game with no winner.
  - **Limitation:** `Game` blocks on stdin during your turn, so a vanished opponent is noticed only after your next input.
- **MCP server (`battleship-mcp`):** Claude Code (or any MCP client) is the guest in a game a human hosts. `GameTools` wraps a `Session` made by an injected factory: `RemoteSession` in `main.cpp`, `LocalSession` in tests.
  - **Two protocol eras** (`McpServer`):
    - modern 2026-07-28 requests carry `io.modelcontextprotocol/protocolVersion` and `clientCapabilities` in `params._meta` (missing gives `-32602`, an unknown version gives `-32022` with `data.supported`); `server/discover` is implemented
    - legacy clients send `initialize` first (2025-11-25 back to 2024-11-05), after which requests without `_meta` are accepted
    - every result has `resultType: "complete"` and `_meta` serverInfo; notifications are never answered
  - **Stateless protocol, so explicit handles:** `join_game` returns a `game_id` that every other tool takes, never relying on the connection. Up to `kMaxGames` games at once.
  - **Waiting:** `fire` waits up to 10 s for the host's verdict. `wait_for_turn` waits up to `timeout_seconds` (default 120, max 600), then says "Still waiting…" so the model calls again. Claude Code's tool timeout is long (about 28 h), but its stdio idle timeout is 30 min. Both use `Session::waitForEventFor`.
  - **Errors:** bad arguments and game errors come back as `isError: true` results the model can act on. Only an unknown tool or a malformed `tools/call` is a protocol error.
  - **stdout carries only MCP messages:** nothing else may print to stdout in `battleship-mcp`. IXWebSocket prints only from its server code, which the guest doesn't use.
  - **Testing by hand:** host in tmux, then pipe JSON-RPC lines into `./build/battleship-mcp` (with `_meta` as above) and type the host's moves with `tmux send-keys -l`.
- **Network security:** treat everything from the other side as hostile.
  - **Strings:** `Protocol::decode` runs every string field through `safeText` (`net/SafeText.h`), which drops control characters, C1, bidi overrides and invalid UTF-8, and caps length at `kMaxNetworkName`/`kMaxNetworkMessage`. Decode errors are cleaned too, because they can quote input. Any new string field or error text from the network must go through it. `--name` is rejected unless it's already clean.
  - **Who joins:** `HostSession` accepts only connections to `/<joinCode>` (8 characters from `std::random_device`, never from the seeded generator) whose `Origin` isn't `http(s)://`, at most `kMaxCandidates` at once.
    - The first valid `hello` takes the seat; the other candidates are refused. Every refusal sends an `error` and closes the connection (`refuse`).
    - A candidate silent past `helloTimeout` (10 s; tests pass less) is closed by `refuseSilentCandidates`, which `waitForOpponent` runs at least once a second.
    - After `kMaxInvalidMessages` invalid messages, the guest is disconnected.
  - **Guest checks:** `RemoteSession` checks the welcome (`checkWelcome`: size in range, fleet sane, its ships equal to the fleet and passing `validateBoard`) and every shot.
    - It recomputes the host's shots at its own board and compares; results of its own shots must be possible.
    - A violation calls `hostBrokeRules`, which sends an `Error` event, sets `aborted_` and closes the socket.
  - **Flooding:** `EventQueue` holds at most 256 items (`push` returns false when full). A flooding peer is closed. "Connection closed" notices use `pushAlways`, so they're never lost.
  - **Remaining risk:** IXWebSocket (v11.4.5 and v11.4.6) has no maximum message size, so a connected peer could exhaust memory with one huge frame. The join code limits this to the invited friend. `wss://` relies on IXWebSocket's default certificate check against system CAs, which must not be turned off.
- **Match:** in a local game seat 0 is you and seat 1 is the AI (`LocalSession::kYou`/`kAi`), and you fire first. `makeRandomMatch` (in `Fleet.h`) places seat 1's fleet first, then seat 0's, so a seed gives the same boards; don't build both `Player`s inside one call's argument list, whose evaluation order is unspecified. `Match::fire(seat, cell)` is the only way to shoot. It rejects shots out of turn, off the board, repeated or after the game is over (`std::invalid_argument`). It passes the turn after every shot and returns a `ShotOutcome`, whose `sunk` holds the whole `Ship` so its cells can be revealed. `Board::fire` itself doesn't reject repeats.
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
