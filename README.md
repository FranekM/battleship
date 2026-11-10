# C++ terminal Battleship

A battleship-style game for the terminal, written in C++17. Each player has one board, sized for each game from the command line. Both fleets are placed at random, and the game draws the boards with ANSI escape codes and Unicode box-drawing characters.

> Early stage: you can fire shots at the hidden opponent fleet. Turns, an opponent that fires back and a win condition are not implemented yet.

## Requirements

- A C++17 compiler (g++ or clang++)
- CMake 3.14 or newer
- A terminal with ANSI colour and UTF-8 support. The default 10×10 game needs about 60×22 characters; the largest, 26×26, needs about 120×40.

## Build

```sh
cmake -B build
cmake --build build
```

## Tests

The unit tests use [Catch2](https://github.com/catchorg/Catch2), which CMake downloads the first time you configure. Add `-DBATTLESHIP_BUILD_TESTS=OFF` to the first `cmake` command to build without them.

```sh
ctest --test-dir build
```

## Run

```sh
./build/battleship                          # 10x10 board, default fleet
./build/battleship 12 8                     # 12 rows x 8 columns
./build/battleship 15 15 --boats 3 --carriers 2
./build/battleship --seed 42                # the same ship positions every time
```

The opponent's board is on the left, with its ships hidden. Your board is on the right.

### Command-line options

```
battleship [ROWS COLS] [--boats N] [--subs N] [--cruisers N] [--carriers N] [--seed N] [--help]
```

| Option | Meaning | Default |
|--------|---------|---------|
| `ROWS COLS` | Board size. Give both or neither; each is 5–26. | `10 10` |
| `--boats N` | Boats, length 2 | 2 |
| `--subs N` | Submarines, length 3 | 1 |
| `--cruisers N` | Cruisers, length 4 | 1 |
| `--carriers N` | Carriers, length 5 | 1 |
| `--seed N` | Seed for the random placement, to replay the same game | random |

Both players get the same fleet. Ships are placed at random, horizontally or vertically, and never overlap. If the fleet can't fit on the board (for example `5 5 --carriers 9`), the game says so and exits.

### Commands

Type these at the `cmd:` prompt and press Enter:

| Input | Action |
|-------|--------|
| a cell, e.g. `B7` or `e10` | Fire at that cell of the opponent's board: row letter, then column number, in either case. The result appears above the prompt, and the cell is marked in red for a hit or with a light shade for a miss. |
| `/exit` (or `/quit`, `/q`) | Quit. |

Every command other than a shot starts with `/`.

## Project layout

```
src/game/     game rules and state: Ship, Board, Player, Fleet (random placement), FleetValidator
src/io/       loading and saving fleet files (kept for manual placement, not used yet)
src/render/   terminal drawing: Screen, Views, Layout
src/app/      Game (command loop and commands) and Options (command-line parsing)
tests/        unit tests (Catch2)
```

## License

MIT with an added restriction on AI training. See [LICENSE](LICENSE).
