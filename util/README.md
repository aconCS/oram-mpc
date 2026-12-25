# Utilities

Run from the project root.

## `data_generator.py`

Generates the dataset `data/full_table.csv` (see [Dataset](../README.md#dataset)), seeded so that the output is reproducible:
```bash
python util/data_generator.py
```

## `plot.py`

Plot benchmark results: one chart per metric, cost against table size n (log-log).

```bash
python util/plot.py results/local/<date>/results.csv
python util/plot.py results/local/<date>/results.csv results/wan/50ms-1Gbit-<date>/results.csv --out results/compare
```

Plots go to plots/ next to the first CSV unless --out is given.
Each CSV is one run of oram/linear/benchmark.py. Colour and marker show the
operation, line style shows the run (its path under results/), so several runs (e.g.
different network settings) can be compared in one chart.

It writes one PNG per metric (`time_ms.png`, `sent_kib.png`, `rounds.png`, `peak_kib.png`)
and `overview.png` with all of them. The memory chart is skipped when the run used `--no-memory`.
