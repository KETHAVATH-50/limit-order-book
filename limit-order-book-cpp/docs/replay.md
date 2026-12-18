# Replay and command reference

Run all commands from the repository root after `make demo`. The examples use the default flat store.

## A six-event replay


```sh
./build/book examples/six-events.txt
```

| Command | What changes |
| --- | --- |
| `SELL A 100 5` | A opens the queue at 100. |
| `SELL B 100 7` | B joins behind A. |
| `SELL C 101 4` | C opens the next price level. |
| `BUY D 101 8` | D takes five units from A and three from B, all at 100. |
| `CANCEL B` | B's four unfilled units leave the book. |
| `BUY E 101 6` | E takes four units from C and rests the remaining two at 101. |
| `BOOK` | The only resting order is E. |

Each trade prints the maker ID, taker ID, execution price and quantity. The resting order sets the trade price.

```text
TRADE A D 100 5
TRADE B D 100 3
CANCELLED B
TRADE C E 101 4
BID E 101 2
END
```

Use `./build/book --map examples/six-events.txt` to replay the same orders through the other store. Run `./build/book` with no file to read commands from standard input.

## Commands

| Input | Behavior |
| --- | --- |
| `BUY id price qty` or `SELL id price qty` | Match eligible orders and rest any remainder at the limit. |
| `MBUY id qty` or `MSELL id qty` | Sweep available levels and expire any unfilled quantity. |
| `IOC_BUY id price qty` or `IOC_SELL id price qty` | Match immediately up to the limit and expire the rest. |
| `FOK_BUY id price qty` or `FOK_SELL id price qty` | Execute the full size at eligible prices or expire without a fill. |
| `CANCEL id` | Remove a live order's remaining quantity. |
| `AMEND id price qty` | Set remaining size. A same-price reduction keeps priority. An increase or price change re-enters the book. |
| `TOP`, `DEPTH`, `BOOK` | Print the best levels, aggregated levels or individual orders. Each snapshot ends with `END`. |

Prices are integer ticks from 1 to 65,535. Quantities must be positive integers. Accepted IDs cannot be reused during a session. By default, the book supports 1,000,000 IDs and 65,536 resting orders. At capacity it rejects new ordinary limit orders before attempting a match. The parser reports semantic errors with `REJECT` and stops on malformed syntax.

See the [amendment](../examples/amend.txt) and [time-in-force](../examples/time-in-force.txt) examples. To export snapshots, run `./build/book --quotes examples/six-events.txt` or substitute a longer input file. The CSV columns are `step,bid,bid_qty,ask,ask_qty`. Only accepted updates with liquidity on both sides produce rows.

[Back to the project](../README.md)
