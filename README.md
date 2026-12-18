# Adaptive Cache Engine

A command-line cache simulator written in C++17. It implements **FIFO** and **LRU** replacement and an **Adaptive** mode that switches between them at runtime, based on which policy would have done better on the most recent requests. Built-in workload generators and a `COMPARE` command let you test all three policies on exactly the same request sequence.

## Features

- **FIFO** and **LRU** caches: `O(1)` `GET` / `PUT` / `REMOVE` (hash map + doubly linked list)
- **Adaptive mode**: replays the last `W` GET requests on two shadow caches (FIFO and LRU) every `E` requests and switches to the better policy; on a tie the current policy is kept
- Switching policy at runtime keeps the cache content and order, and the statistics are not reset
- **Workloads**: four reproducible generators (seeded) and a plain-text workload file format
- **`COMPARE`**: runs one workload on fresh FIFO, LRU and ADAPTIVE caches and prints a table
- Statistics: hits, misses, hit rate, evictions, policy switches
- Unit tests with [Catch2](https://github.com/catchorg/Catch2)

## Build

Requirements: a C++17 compiler, CMake 3.16+, and an internet connection the first time (CMake downloads Catch2).

```bash
git clone https://github.com/nikitaito/Adaptive-Cache-Engine.git
cd Adaptive-Cache-Engine

cmake -S . -B build
cmake --build build
```

This creates two programs in `build/`: `cachesim` (the simulator) and `tests`.
(With Visual Studio / multi-config generators they are in `build/Debug/` or `build/Release/`.)

## Run

```bash
./build/cachesim                          # interactive session
./build/cachesim --no-prompt < script.txt # run a script, no prompt in the output
./build/tests                             # run the unit tests
```

Type commands at the `cache>` prompt. Command names are case-insensitive; keys are not. Use `EXIT` or `Ctrl+D` to quit.

```text
cache> CREATE 3
OK  (capacity 3)
cache> MODE LRU
OK  (mode LRU)
cache> PUT A 1
cache> GET A
HIT: 1
cache> STATS
```

## Commands

| Command | Description |
|---|---|
| `CREATE <capacity>` | Create an empty cache (positive integer). An existing cache and its stats are replaced. |
| `PUT <key> <value>` | Insert or update a key. The value may contain spaces. Evicts when the cache is full. |
| `GET <key>` | Read a key; records a hit or a miss. |
| `REMOVE <key>` | Delete a key if present. |
| `DISPLAY` | Show the content in policy order (oldest → newest for FIFO, least → most recently used for LRU). |
| `STATS` | Hits, misses, hit rate (`N/A` before the first GET), evictions, size, and switches. |
| `MODE FIFO` / `MODE LRU` | Change the replacement policy; content is kept. |
| `MODE ADAPTIVE [W E]` | Adaptive mode with window `W` and evaluation interval `E` (defaults: `W=100`, `E=25`). |
| `CLEAR` | Remove all entries (stats are kept). |
| `SEED <value>` | Seed for the random workload generators (default `1`). |
| `REPLAY <workload> [length]` | Run a workload on the **current** cache. |
| `COMPARE <workload> [length]` | Run a workload on three **fresh** caches (FIFO, LRU, ADAPTIVE) with the same capacity and `W`/`E`; the current cache is untouched. |
| `EXIT` | Quit. |

## Workloads

`<workload>` is a generator name or the path of a workload file. `length` is the number of requests (default `2000`); for a file it keeps only the first `length` lines.

| Name | Pattern |
|---|---|
| `hotset` | 80% of requests go to a small hot set (¾ of the capacity), the rest to a much larger pool of cold keys |
| `scan` | Every key is requested exactly once (`1, 2, 3, ...`) |
| `scanhot` | Hot set warm-up, then a long scan, then the hot set again |
| `changing` | The hot set changes halfway through (set A → set B) |

The same `SEED` always produces the same sequence (`scan` and `scanhot` are not random).

**Workload file format** — one request per line; blank lines and lines starting with `#` are ignored:

```text
# my workload
GET A
PUT B some value
REMOVE C
```

On a `GET` miss, `REPLAY` / `COMPARE` insert the key afterwards (as `v<key>`), like a real cache that loads the data on a miss.

## How Adaptive mode works

1. Only `GET` requests are recorded, in a ring buffer holding the last `W` keys.
2. After the first `W` GETs, and then every `E` GETs, the controller replays those `W` keys on two empty shadow caches (one FIFO, one LRU) with the same capacity as the real cache.
3. The policy with more hits wins. On a tie the current policy stays.
4. If the winner is different, the real cache switches to it and the `Switches` counter increases.

The shadow caches never change the real cache's content or statistics. Entering `ADAPTIVE` mode keeps the current policy and starts with an empty window.

## Screenshots

**LRU** — reading `A` makes it recently used, so `PUT D` evicts `B`:

![LRU session](docs/images/01-lru.png)

**FIFO** — the same steps, but the oldest entry (`A`) is evicted even though it was just read:

![FIFO session](docs/images/02-fifo.png)

**Adaptive mode** — `STATS` shows the active policy, the window settings and the number of switches:

![Adaptive mode](docs/images/03-adaptive.png)

**REPLAY** — run a generated workload on the current cache:

![REPLAY](docs/images/04-replay.png)

**COMPARE** — one workload on FIFO, LRU and ADAPTIVE side by side:

![COMPARE](docs/images/05-compare.png)

## Project structure

```text
include/
  core/        ICache interface, FIFO, LRU, doubly linked list, Stats
  adaptive/    RingBuffer, AdaptiveController
  engine/      CacheEngine (modes, statistics, policy switching)
  workload/    Workload type, generators, runner (REPLAY/COMPARE), file I/O
  cli/         CommandParser, Repl
src/           implementations (+ main.cpp)
tests/         Catch2 unit tests
docs/images/   screenshots used in this README
```
## Authors

Built by two developers who kept the hot set warm and evicted a lot of sleep.

| Author | GitHub |
|---|---|
| **Nikan** | [nikitaito](https://github.com/nikitaito) |
| **Yusef** | [Yusef-20](https://github.com/Yusef-20) |

```text
cache> STATS
Coffee hit rate: 100.00%
Bugs evicted: all of them (we hope)
Contributors: 2
```