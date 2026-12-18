# Limit order book and matching engine

This C++20 simulator matches orders for a single instrument. Two storage implementations share one set of price-time priority rules. A Python reference checks the resulting trades and book state after every command.

The [matching loop](limit-order-book-cpp/include/book.hpp) handles limit and market orders, partial fills, cancellations, amendments, immediate-or-cancel (IOC) and fill-or-kill (FOK) orders. A separate [C++17 baseline](limit-order-book-cpp/baseline/book.hpp) shows the smaller map-and-list implementation.

![Order processing latency at p50, p99 and p99.9](limit-order-book-cpp/docs/latency.svg)

In the [recorded run](limit-order-book-cpp/examples/engines.csv), both engines produced **546,205 fills** from the same **1,000,000 decoded commands**, with matching output digests. The map implementation processed 9.15 million commands per second and the flat implementation processed 34.12 million. These figures describe one synthetic workload.

## Run a replay

Use a C++20 compiler, Make and Python 3.9 or newer on Linux or macOS. Python is only needed for the tests. There are no third-party libraries.

Start at the repository root. Run the remaining commands from inside the project folder.

```sh
cd limit-order-book-cpp
make demo
make test
make benchmark
```

To select Clang explicitly, run `make clean` followed by `make CXX=clang++ test`. Keep assertions enabled when testing.

The [six-event example](limit-order-book-cpp/examples/six-events.txt) places two asks at 100. A buyer takes all five units from the first ask and three from the second. After a cancellation and another trade, two units remain bid at 101.

```sh
./build/book examples/six-events.txt
./build/book --map examples/six-events.txt
```

Both commands should produce the same [expected output](limit-order-book-cpp/examples/expected.txt). The [replay guide](limit-order-book-cpp/docs/replay.md) explains each fill, amendment rules, time in force and CSV export.

## Storage design

| Operation | [Map and list](limit-order-book-cpp/include/map_store.hpp) | [Flat storage](limit-order-book-cpp/include/flat_store.hpp) |
| --- | --- | --- |
| Price levels | Ordered maps of FIFO lists | Direct price slots with head and tail indices |
| Find a live order | Hash table of price-level and list iterators | Order ID indexes a pool slot |
| Find the best price | First ask or last bid in the map | Scan a three-level bitmap of occupied prices |
| Rest a new order | O(log L) for L active prices plus expected hash work | O(1) within the configured bounds |
| Cancel by ID | Expected amortized O(1) | O(1) |
| Memory | Nodes allocated as orders arrive | Fixed price arrays, preallocated order pool and reusable slots |

Both stores scan the live book before committing a FOK order. Calculating aggregate depth at one price visits that queue. The flat store trades a larger up-front allocation for predictable access to bounded integer prices and IDs.

The [SPSC ring](limit-order-book-cpp/include/ring.hpp) passes commands from one producer to a single matching thread. The producer publishes completed writes with release ordering and the consumer observes them with acquire ordering. The book itself has one owner. Fill callbacks run synchronously and must neither throw nor re-enter the book.

## Benchmark results

The [workload](limit-order-book-cpp/src/workload.hpp) repeats 10,000 blocks. Each contains 64 limit orders, 16 cancellations, 10 amendments and 10 market orders. The final two market orders clear the book, keeping it shallow. The [benchmark](limit-order-book-cpp/src/benchmark.cpp) warms up both engines, records per-command durations and measures throughput in a separate pass. Timing includes the response digest and excludes parsing, construction, network I/O and the threaded pipeline.

The saved sample used GCC 14.2, C++20 and `-O3` on virtualized x86-64 Linux reporting an AMD EPYC 9V74. The map run comes first. CPU scheduling, compiler flags and run order can affect results. Run `make benchmark` to write fresh measurements to `results/engines.csv` and `results/cancel.csv`.

### When does indexing a queue help?

The [cancellation benchmark](limit-order-book-cpp/src/cancel_bench.cpp) measures integer ID lookup and erasure at one known price. Each method drains a fresh queue in the same shuffled order, with one warm-up and 20 timed rounds. The queue shrinks after each cancellation. Initial construction of the index is outside the timer.

| Starting depth | Samples per method | Linear scan p99 | Hash index p99 |
| ---: | ---: | ---: | ---: |
| 16 | 320 | 90 ns | 90 ns |
| 4,096 | 81,920 | 5,000 ns | 110 ns |

These are the [archived C++17 measurements](limit-order-book-cpp/examples/cancel-cpp17.csv) from GCC 14.2 with `-O2 -g` on a virtualized AMD EPYC 7763. The 97.8% reduction applies to the longer queue in that run. The short queue showed no p99 improvement. Run `make baseline-benchmark` to repeat the C++17 experiment. The [C++20 sample](limit-order-book-cpp/examples/cancel.csv) uses different build settings and hardware.

## Verification

| Command | Coverage |
| --- | --- |
| `make test` | [Unit checks](limit-order-book-cpp/tests/unit.cpp), [replay edge cases](limit-order-book-cpp/tests/edges.py), exact output for the example, an independent [Python reference](limit-order-book-cpp/tests/oracle.py) and the threaded replay |
| `make pipeline` | Compares direct and threaded execution over 200,000 commands |
| `make baseline` | Builds the C++17 replay and runs its own deterministic and randomized checks |
| `make sanitize` | Runs 10 seeds under AddressSanitizer and UndefinedBehaviorSanitizer on supported systems |

The Python reference scans a list to find the next eligible maker. Both C++20 stores must match its fills, rejects, expirations and complete snapshots after 100 seeds of 500 instructions each. A mismatch saves the command stream and the two outputs under `build/`.

The unit test also counts ordinary C++ heap allocations on a sequence of flat-store updates. The parser, output code, user callbacks and initial setup can allocate.
