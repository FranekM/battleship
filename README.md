# C++ terminal Battleship

A battleship-style game for the terminal, written in C++17. You play against a computer opponent at one of three levels, or against a friend over the network. Each player has one board, sized for each game from the command line. Both fleets are placed at random, and the game draws the boards with ANSI escape codes and Unicode box-drawing characters.

## Requirements

- A C++17 compiler (g++ or clang++)
- CMake 3.14 or newer
- For playing over the internet through a `wss://` tunnel: OpenSSL headers (Debian/Ubuntu: `sudo apt install libssl-dev`), installed before the first `cmake`. Without them the game still builds, but supports only `ws://` (same network, Tailscale and similar). CMake prints which one you got.
- A terminal with ANSI colour and UTF-8 support. The default 10×10 game needs about 60×22 characters; the largest, 26×26, needs about 120×40.

## Build

```sh
cmake -B build
cmake --build build
```

## Tests

The first configure downloads the libraries the game uses ([IXWebSocket](https://github.com/machinezone/IXWebSocket) and [nlohmann/json](https://github.com/nlohmann/json)) and the test framework.

The unit tests use [Catch2](https://github.com/catchorg/Catch2), which CMake downloads the first time you configure. Add `-DBATTLESHIP_BUILD_TESTS=OFF` to the first `cmake` command to build without them.

```sh
ctest --test-dir build              # everything
ctest --test-dir build -L net       # one module: game, ai, io, app, net or mcp
```

The tests mirror the source folders (`tests/game/` tests `src/game/`, and so on), with one test program per module.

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
battleship [ROWS COLS] [fleet options] [--seed N] --host [--port N] [--bind ADDR] [--name NAME]
battleship --join URL [--name NAME]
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
| `--host` | Host a game and wait for a friend to join (see below) | |
| `--port N` | Port to listen on with `--host` | 7777 |
| `--bind ADDR` | Address to listen on with `--host`; `127.0.0.1` when friends come in only through a tunnel | `0.0.0.0` (all) |
| `--join URL` | Join a friend's game with the address the host shares: `ws://…/<code>` or `wss://…/<code>` | |
| `--name NAME` | Your name, shown to your opponent (up to 16 printable characters) | `PLAYER` |

Both players get the same fleet. Ships are placed at random, horizontally or vertically, and never overlap. If the fleet can't fit on the board (for example `5 5 --carriers 9`), the game says so and exits.

### Commands

Type these at the `cmd:` prompt and press Enter:

| Input | Action |
|-------|--------|
| a cell, e.g. `B7` or `e10` | Fire at that cell of the opponent's board: row letter, then column number, in either case. The opponent fires back straight after. |
| `/exit` (or `/quit`, `/q`) | Quit. |

Every command other than a shot starts with `/`.

## Playing with a friend

One player hosts and chooses the board and fleet; the other joins. The host's game runs the match, places both fleets and decides who goes first. The guest only ever learns where the host's ships are when they sink.

When you host, the game prints a **join code**, e.g. `8nhcjqxe`, which is part of the join address. Only someone with the code can join, so share it only with the friend you're playing.

**On the same network** (or over Tailscale):

```sh
./build/battleship 12 12 --host --name Bartek                      # host: prints the join code
./build/battleship --join ws://192.168.1.20:7777/8nhcjqxe --name Ola  # friend: host's address + code
```

**Over the internet**, without opening ports, put a free [Cloudflare quick tunnel](https://developers.cloudflare.com/cloudflare-one/connections/connect-networks/do-more-with-tunnels/trycloudflare/) in front of the host. This needs a build with OpenSSL (see Requirements):

```sh
./build/battleship --host --bind 127.0.0.1             # host, terminal 1: prints the join code
cloudflared tunnel --url http://localhost:7777         # host, terminal 2: prints https://<words>.trycloudflare.com
./build/battleship --join wss://<words>.trycloudflare.com/8nhcjqxe    # friend
```

`--bind 127.0.0.1` keeps the game reachable only through the tunnel, not from your local network.

Then play as usual. "Opponent's turn..." shows while your friend is aiming. If either player quits or the connection drops, the other sees "your opponent left the game".

**Safety:**
- Nothing the other player sends can control your terminal: names and messages are stripped of control characters.
- The joining player checks every message from the host, including every result for a shot at its own board. A host that sends something impossible ends the game with "the host broke the rules".
- The host still holds both fleets, so play with people you trust not to peek.

## Play against Claude Code

`battleship-mcp` is an [MCP](https://modelcontextprotocol.io) server that lets Claude Code join a game you host and play against you. It's built alongside the game.

Register it with Claude Code once, then restart Claude Code:

```sh
claude mcp add battleship -- /path/to/battleship/build/battleship-mcp
```

Then, for each game:

```sh
./build/battleship --host --bind 127.0.0.1      # prints the join address with its code
```

Tell Claude, for example: *"Let's play battleship. Join ws://127.0.0.1:7777/8nhcjqxe"*.
- Claude joins as your opponent, and you play in your terminal as usual.
- On its turn it fires; on yours it waits until you've shot.

Claude plays like any other guest: it sees its own board and the results of its own shots, never your ships, and your game checks every move it makes.

The tools Claude gets are `join_game`, `get_state`, `fire`, `wait_for_turn` and `leave_game`. The server speaks MCP 2026-07-28 and also accepts the older `initialize`-based versions back to 2024-11-05.

## Project layout

```
src/game/     game rules and state: Ship, Board, Player, Match (turns, sinking, winner),
              TrackingGrid (what you know of the opponent), Fleet (random placement), FleetValidator
src/ai/       computer opponents: easy, normal and hard shot strategies
src/io/       loading and saving fleet files (kept for manual placement, not used yet)
src/render/   terminal drawing: Screen, Views, Layout
src/net/      online play: Protocol (JSON messages), SafeText, HostSession, RemoteSession
src/app/      Game (terminal UI), Session + LocalSession (a match vs the AI), Command, Options
src/mcp/      battleship-mcp: MCP server (McpServer), its tools (GameTools) and text boards (TextView)
tests/        unit tests (Catch2), one folder per module, shared helpers in tests/support/
```

## License

MIT with an added restriction on AI training. See [LICENSE](LICENSE).
