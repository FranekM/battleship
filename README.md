# C++ terminal Battleship

A battleship-style game for the terminal, written in C++14. Each player has three boards: **AIR**, **SEA** and **UNDER**. The game draws them with ANSI escape codes and Unicode box-drawing characters, and reads each fleet's ship positions from a plain-text config file.

> Early stage: you can load fleets, fire shots at the hidden opponent fleet and save positions. Turns, an opponent that fires back and a win condition are not implemented yet.

## Requirements

- A C++14 compiler (g++ or clang++)
- CMake 3.12 or newer
- A terminal with ANSI colour and UTF-8 support, at least 90×50 characters

## Build

```sh
cmake -B build
cmake --build build
```

The build copies the fleet configs from `data/` next to the binary.

## Run

Start the game from the build directory. It looks for `player1.txt` and `player2.txt` in the current directory.

```sh
cd build
./battleship
```

### Commands

Type these at the `cmd:` prompt:

| Command | Action |
|---------|--------|
| `fire`  | Fire at the opponent. You are asked for a board (`AIR`, `SEA` or `UNDER`), a row letter (`A`–`J`) and a column number (`1`–`10`). Hits are marked in red on the opponent's board and misses with a light shade. Confirm the result with `q`. |
| `out`   | Save both fleets. You are asked for a filename for each player. |
| `err`   | Show the error screen with a message you type in. |
| `q`     | Quit. |

## Fleet configuration

A config file has three sections. Each ship goes on its own line inside its board's section:

```
AIR:
jet 1 1 2 HOR
SEA:
carrier 1 1 5 HOR
destroyer 3 6 4 VER
UNDER:
sub 6 6 3 VER
```

Each line has the form `name x y size direction`:

- `x` is the column (1–10) and `y` is the row (1–10, shown as A–J).
- `size` is the ship's length in cells.
- `direction` is `HOR` (the ship extends right from its starting cell) or `VER` (it extends down).

The game checks every ship against its board's bounds at startup. If one doesn't fit, it shows an error screen and exits.

## Project layout

```
src/game/     Board, Ship, Group (player)
src/render/   terminal rendering: BasicASCII, Drawable, Matrix, Pixel
src/main.cpp  game loop and commands
data/         default fleet configs
```

## License

MIT with an added restriction on AI training. See [LICENSE](LICENSE).
