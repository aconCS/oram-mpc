# Results

Output of `oram/linear/benchmark.py`. Every run saves `results.csv` and `report.md` in its own folder, named automatically:
- local runs: `results/local/<date>/`
- under the network emulator: `results/wan/<delay>-<rate>-<date>/`, e.g. `results/wan/50ms-1Gbit-2026-12-24_153012/`

Plot a run (the PNGs go to `plots/` inside that run's folder):
```bash
python util/plot.py results/local/<date>/results.csv
```

Older runs from before automatic naming:
- `local/local.csv`: local, n = 1 to 100
- `local/local_n1000.csv`: local, n = 1 to 1000
- `wan/wan.csv`, `wan/wan.md`, `wan/plots/`: 50 ms latency, n = 10 to 10 000

## Output

The terminal, the CSV and the Markdown report use the same columns and units:

| column (CSV name) | meaning |
|---|---|
| `n` | table size in rows |
| `op` | `setup` (secret-sharing the table) or one of the four ORAM operations |
| `time_ms` | wall-clock time of the slowest party, median over `--repeat` runs, in ms |
| `sent_kib` | data sent, summed over all parties, in KiB |
| `messages` | messages sent, summed over all parties |
| `rounds` | sequential communication rounds (each costs one network round-trip) |
| `peak_kib` | largest Python memory growth of any party, in KiB (0 with `--no-memory`) |

The Markdown report starts with the run settings (date, parties, sizes, repeat, seed),
then has the full table and a smaller "time per size" table with one column per operation.
