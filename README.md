# ORAM in MPC

This project implements and compares two kinds of Oblivious RAM (ORAM) inside secure multi-party computation (MPC): Linear ORAM in Python with [MPyC](https://github.com/lschoe/mpyc) (3 parties), and Circuit ORAM in C++ with the [EMP toolkit](https://github.com/emp-toolkit) (2 parties).

```
oram-mpc/
├── oram/
│   ├── linear/     Linear ORAM in MPyC, with its benchmark
│   └── circuit/    Circuit ORAM in C++ with EMP
├── network/        network emulator (latency, bandwidth, loss)
├── util/           dataset generator and plotting script
├── data/           the dataset (generated, not in git)
└── results/        benchmark results and plots
```

- [`oram/linear/README.md`](oram/linear/README.md): Linear ORAM, running and benchmarking it
- [`oram/circuit/README.md`](oram/circuit/README.md): Circuit ORAM, EMP setup
- [`util/README.md`](util/README.md): the helper scripts
- [`results/README.md`](results/README.md): the benchmark output and how to read it

## Dependencies

Install all required dependencies using:
```bash
pip install -r requirements.txt
```

## Dataset
The dataset is stored in `data/full_table.csv` (2^24 rows)

| Column | Type | Description |
|-|-|-|
| `bsn` | integer | 9-digit Dutch citizen service number (BSN), unique per row |
| `blood_type` | string  | One of 8 blood types: O+, A+, B+, AB+, O−, A−, B−, AB− |
| `blood_code` | integer | Blood type encoded as 0–7, since `secint` can't hold strings |

To regenerate it (seeded so that the output is reproducible):
```bash
python util/data_generator.py
```

## Network emulation

### First-time installation ()

**Windows:** Install Ubuntu WSL2 from an Administrator PowerShell session, if needed:

```powershell
wsl --install -d Ubuntu
```

Open Ubuntu and navigate to the repository (adjust the Windows username/path as necessary):

```bash
cd /mnt/c/Users/fthef/Documents/oram-mpc
sudo apt update
sudo apt install -y iproute2 python3 python3-venv
python3 -m venv .venv
.venv/bin/python -m pip install mpyc pandas openpyxl numpy gmpy2
```

Confirm dependencies:

```bash
.venv/bin/python -c "import mpyc, pandas; print('Dependencies OK')"
```

**Important:** `network/launcher.py` must invoke the project's virtual-environment interpreter (`os.path.abspath('.venv/bin/python')`), **not** `sys.executable`, because launching the network command with `sudo python3` otherwise selects system Python and may cause `ModuleNotFoundError`.


### run an experiment

 1. Create network
 ```
sudo .venv/bin/python -m network.cli setup
```

 2. Configure conditions (example: Party 1, 50ms latency)
 ```
sudo .venv/bin/python -m network.cli set --party 1 --latency 50
```

3. Check configuration
```
sudo .venv/bin/python -m network.cli status
```

 4. Run MPyC experiment
 ```
sudo .venv/bin/python -m network.launcher oram/linear/benchmark.py
```

 5. Reset network conditions (optional)
 ```
sudo .venv/bin/python -m network.cli reset
```

 6. Remove network when finished
 ```
sudo .venv/bin/python -m network.cli teardown
```

The network emulator creates three isolated network namespaces for the MPC
parties. Each party has its own virtual interface and IP address, and traffic
between them passes through a virtual bridge.

This makes it possible to test the MPC setup under network conditions such as
latency, jitter, packet loss and bandwidth limits.

### Network setup

| Party | Namespace | IP address |
|---|---|---|
| 0 | mpc0 | 10.10.0.10 |
| 1 | mpc1 | 10.10.0.11 |
| 2 | mpc2 | 10.10.0.12 |

The namespaces are connected through a Linux bridge. Traffic control (`tc`)
is used on each party's interface to apply network conditions.

### Commands

Network conditions can be set for an individual party:

```bash
sudo .venv/bin/python -m network.cli set --party 1 --latency 50
```

The current traffic control configuration can be checked with:

```bash
sudo .venv/bin/python -m network.cli status
```

### Testing

Connectivity was tested by pinging between parties:

```bash
sudo ip netns exec mpc0 ping -c 5 10.10.0.11
sudo ip netns exec mpc1 ping -c 5 10.10.0.10
```

Latency was tested by adding a 50 ms delay to Party 1. The round trip time
between Party 0 and Party 1 increased to roughly 50 ms in both directions.

When a 50 ms delay was applied to both Party 0 and Party 1, the round trip
time increased to roughly 100 ms. This confirmed that delays from both
parties are added together across the round trip.

Jitter, packet loss and bandwidth limits were also tested. The 10 Mbps
bandwidth limit was verified using `iperf3`, with one party acting as the
server and another as the client.

Combined conditions were tested by applying latency, jitter, packet loss and
bandwidth limits at the same time. Invalid values were also tested and were
rejected by the CLI.

### Reset and teardown

Traffic shaping can be removed with:

```bash
sudo .venv/bin/python -m network.cli reset
```

After resetting, all parties showed `noqueue`, confirming the traffic shaping
rules had been removed.

The network can be removed with:

```bash
sudo .venv/bin/python -m network.cli teardown
```

After teardown, no `mpc*` namespaces or interfaces remained.

## TODOs 
- check bigger datasets (and write down size + time), 
- unit tests ?, 
- simulation of real network (termianls with different-I ids) check here [https://mpyc.readthedocs.io/en/latest/cli.html]
