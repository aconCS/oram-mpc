# Linear ORAM basic implementation

Just as in project description: "The trivial ORAM construction is “Linear ORAM”: To read position ‘i‘, you
construct a secret unit vector with a one at position ‘i’ and take the inner
product with the array A. To write value ‘v‘, add ‘(v - A[i])’ times that unit
vector. It needs no client state, but every access costs O(n) work, so it only
makes sense for small arrays."

| File | What it does |
|---|---|
| `linear.py` | The ORAM operations, plus an interactive demo |
| `benchmark.py` | Measures every operation on growing table sizes and saves the results |
| `metrics.py` | Per-party cost metrics, used by `benchmark.py` |

## Running the simulation
To run oram/linear/linear.py, open three separate terminals from the project root & paste these three separate commands:

Terminal 1
```bash
python oram/linear/linear.py -M3 -I0
```

Terminal 2
```bash
python oram/linear/linear.py -M3 -I1
```

Terminal 3
``` bash
python oram/linear/linear.py -M3 -I2
```

## Benchmarking

`benchmark.py` measures every operation (setup, lookup/write by index, lookup/write by key)
on tables of growing size. Each table is the first n rows of `data/full_table.csv`, with
n = 1, 10, 100, ..., 10^max-exp.

Run all three parties in one terminal (parties 1 and 2 are spawned automatically):
```bash
python oram/linear/benchmark.py -M3 --max-exp 3
```

or one terminal per party, as with linear.py:
```bash
python oram/linear/benchmark.py -M3 -I0 --sizes 10 100
python oram/linear/benchmark.py -M3 -I1 --sizes 10 100
python oram/linear/benchmark.py -M3 -I2 --sizes 10 100
```

Under the network emulator (see the [main README](../../README.md#network-emulation)):
```bash
sudo .venv/bin/python -m network.launcher oram/linear/benchmark.py --sizes 10 100
```

Every run saves `results.csv` and `report.md` in its own folder, named automatically:
- local runs: `results/local/<date>/`
- under the network emulator: `results/wan/<delay>-<rate>-<date>/`, e.g. `results/wan/50ms-1Gbit-2026-12-24_153012/`

See [`results/README.md`](../../results/README.md) for what the output means.

Useful options:

| option | meaning | default |
|---|---|---|
| `--max-exp k` | sizes 10^0 .. 10^k | 3 |
| `--sizes 16 32 64` | explicit sizes, overrides `--max-exp` | |
| `--ops lookup_by_key ...` | only run these operations | all four |
| `--repeat r` | runs per operation, median time is reported | 3 |
| `--seed s` | seed for which rows are queried and what is written | 1 |
| `--no-memory` | skip memory tracking (it slows Python down, so times are more accurate) | |
| `--table file.csv` | another table with `bsn` and `blood_code` columns | `data/full_table.csv` |

Key operations do n secure comparisons, so they get slow fast: about 1 s at n = 1000 on one
machine (more with memory tracking on), roughly 10x more per step. Start small and raise
`--max-exp` step by step.

### Metrics

From `metrics.py`:

Bytes come from MPyC's own counter (MessageExchanger.nbytes_sent, which
includes MPyC's 12 byte message header).

Rounds are counted with a Lamport clock: every outgoing message carries the
sender's clock as a 4 byte stamp, and receiving a message stamped s moves the
local clock to max(clock, s + 1). The clock then equals the length of the
longest chain of messages that had to wait on each other, i.e. the number of
sequential communication rounds. The stamp is stripped on receipt and not
counted in the byte totals.

Memory is the peak Python heap (tracemalloc) while the operation runs.
tracemalloc slows Python down, so turn it off when you only care about time.
