# C++ terminal Battleship

A battleship-style game for the terminal, written in C++17. You play against a computer opponent at one of three levels. Each player has one board, sized for each game from the command line. Both fleets are placed at random, and the game draws the boards with ANSI escape codes and Unicode box-drawing characters.

> Planned next: playing against friends over the internet.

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
./build/battleship --ai hard                # a tougher opponent
./build/battleship --seed 42                # the same game every time
```

The opponent's board is on the left, with its ships hidden. Your board is on the right. You fire first, then you and the opponent take turns, one shot each. The status line above the prompt shows both shots of the last round, including any ship sunk. Sink the whole enemy fleet to win. When the game ends, the opponent's remaining ships are revealed.

Colours: your ships are green, hits red, misses a light cyan shade, and sunk ships magenta.

### Command-line options

```
battleship [ROWS COLS] [--boats N] [--subs N] [--cruisers N] [--carriers N]
           [--ai easy|normal|hard] [--seed N] [--help]
```

| Option | Meaning | Default |
|--------|---------|---------|
| `ROWS COLS` | Board size. Give both or neither; each is 5–26. | `10 10` |
| `--boats N` | Boats, length 2 | 2 |
| `--subs N` | Submarines, length 3 | 1 |
| `--cruisers N` | Cruisers, length 4 | 1 |
| `--carriers N` | Carriers, length 5 | 1 |
| `--ai LEVEL` | Opponent: `easy` (random shots), `normal` (hunts, then targets around hits), `hard` (works out where ships are most likely to be) | `normal` |
| `--seed N` | Seed for ship placement and the opponent's shots, to replay the same game | random |

Both players get the same fleet. Ships are placed at random, horizontally or vertically, and never overlap. If the fleet can't fit on the board (for example `5 5 --carriers 9`), the game says so and exits.

### Commands

Type these at the `cmd:` prompt and press Enter:

| Input | Action |
|-------|--------|
| a cell, e.g. `B7` or `e10` | Fire at that cell of the opponent's board: row letter, then column number, in either case. The opponent fires back straight after. |
| `/exit` (or `/quit`, `/q`) | Quit. |

Every command other than a shot starts with `/`.

## Project layout

```
src/game/     game rules and state: Ship, Board, Player, Match (turns, sinking, winner),
              TrackingGrid (what you know of the opponent), Fleet (random placement), FleetValidator
src/ai/       computer opponents: easy, normal and hard shot strategies
src/io/       loading and saving fleet files (kept for manual placement, not used yet)
src/render/   terminal drawing: Screen, Views, Layout
src/app/      Game (terminal UI), Session + LocalSession (a match vs the AI), Command, Options
tests/        unit tests (Catch2)
```

## License

MIT with an added restriction on AI training. See [LICENSE](LICENSE).
