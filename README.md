# Circuit ORAM
This repo contains the implementaion of Circuit ORAM as per the paper written by Wang et al. 
The code is written in C++ and uses EMP toolkit for secure multi party computation. It follows 
the paper's main algorithm pseudocode algorithms -> such as Eviction algorithms, the main Access() algorithm. 

We currently chose to implement specificly determinisic eviction, although we may also look into random (see the paper).

NOTE: for coding -> I used the pseudocode from paper + reference the ObliVM which is a Java implementation of this paper. You can have a look at how they code what they code and immitate that in c++. Here is the link: https://github.com/oblivm/ObliVMGC.

NOTE 2: check in with paper if i missed anything, said anything wrong, or something is missing from the todo. I do not guarantee my understanding of what is to be done is complete and factually correct. 

## Background

### Essence of Circuit ORAM
It is a tree based ORAM. This means that unlike Linear, it stored rows of table (= blocks of data) in a tree structure. In our C++ code we use "vector" which is like a flexible array - can grow, can put things randomly in. 

One node = "bucket". In paper they used size of bucket = Z = 2 slots, we can do the same. So a bucket holds Z rows of table. End nodes = leaves = labels. 

Stash = vector logically "above" root of the tree. It stores recently accessed blocks and needs to be emptied. This is done via eviction(). Eviction() = empty the top part of the structure (stash + top part of tree) to free up space for blocks as we fill stash each access and the blocks get pushed downwards the tree.

Label = the leaf a block belongs to. Which means it's stored at the path from stash -> leaf. 

### Eviction
As mentioned -> we move blocks downt the entire ORAM data structure to free up space. In paper they propose multiple ways - random, deterministic (this is what we use). 

Deterministic as I understand it means that there is a math behind choosing which paths we chose to push blocks down through (so we don't just push them random through the tree, but on specific paths stash -> leaf). So the choice of the two leaves to which path from stash leads is deterministic through math. 

NOTE: this still needs to be implemented, but there is an easy pseudocode in paper. I already implemented the bitrev -> so test it and adjust as needed. EvictOnceFast() is already implemented.

Note on efficiency -> the paper improves Path ORAM efficiency in this by doing two preliminary passes before EvictOnceFast() -> paper explains more how and why. 

What it does is 2 runs ahead:
1) vector deepest:
    - loop runs from top of tree to bottom (stash -> leaf)
    - i => the current level in loop
    - deepest[i] => source of the best candidate from levels above i, that can go the deepest from stash (path[0]) to the current bucket path[i]. 
    This vector only shows like the "suggested candidates" - doesn't mean they will actually move.
2) vector target:
    - loop runs from bottom to top (leaf -> stash)
    - i => current level in loop
    - target[i] => the destination of the block that can go deepest in the path (block from currently looked at bucket => which is path[i] in the code).
    So for each bucket => we decide if its most capable (deepest going) block will move and where. It's like a chain reaction in the end -> if you remove a block from somewhere, some new block can arrive at that spot. So target[i] is the thing that tells use how to move blocks. 
Then we have the EvictonceFast() that creates both and then uses that to actually move the blocks. It's called 2x form EvictDeterminist() which I started doing int he main ORAM file -> to perform the eviction on the 2 chosen paths. 

```bash
EvictDeterministic()

In timestep t:
1: Choose two paths, path0 and path1, corresponding to the leaves labeled with
   integers bitrev(2t mod N) and bitrev((2t + 1) mod N), respectively.
   In the above bitrev(i) denotes the integer obtained by reversing the bit order
   of i when expressed in binary.
2: Call EvictOnceFast(path0) and EvictOnceFast(path1)
3: Increase t by 1 for the next access.
```

### The Secure Computation - Garbled Circuits
The EMP toolkit contains the basics like secret numbers SH2PCSession for a connection, it does the garbled circuit evaluation itself. 

Garbled circuits in a nutshell: 
2 parties, A and B compute something from their inputs. Both have inputs 0 and 1. Normally in plain -> this would go through a circuit of evaluations (AND, XOR) and you get 0 or 1. But the inputs should be secret between each other & the figuring out of the computation should as well. 

Garbled mapping of inputs to outputs: A creates an encrypted version of an evaluation table. One wire carries exactly two possible things - 0 and 1 - between the gates (these are output, and mid-computation input wires, as well as initial in/output wires). The inputs, and the outputs/inputs in the middle of computation get all unique labels -> 2 labels per one wire as for its 0 and 1 (each wire, different labels). The output will be decrypted to 0 and 1. So B has no way of recognizing any computation pattern and reconstructing the actual eval table.

To compute -> they must share secretly the inputs. A shouldn't know B's actual input provided, B shouldn't know A's.
- A constructed the encryption => it sends the label corresponding to its input to B.
- B has no clue what the encrypted labels mean (so it doesn't know what to use in combination with A's input secret labels in his own computation).
    - For sharing the secret label for B's input => Oblivious Transfer.
    - B ends up with a label for his real bit without knowing what label would it be for the other bit.
    - A doesn't know which label he actually took. 
    - Result: B now holds labels for A's input wires which it sent to him, as well as his own input label that he needs. 

The garbled table gets re-constructed for each computation (access) so that labels are unique each time. So B never learns any decoding pattern.

## TODOs we still need to do

### What EMP can do
- set up a connection
- turn party's nums into secret values
- provides secret types like UInt_T, Int_T, Bit_T
- operations on secrets: +, -, ==, >, <, &, |, ! and .select() => equialent to if bool comparison but emp version (important, see eviction file)
- constants => numbers that can be compared with secret numbers ( see eviction for constant())
- reveal() => opens the secret value to parties 


### What we have
- data structures that hold the secret values (block, bucket, tree, stash, position map)
- eviction algorithm (partly - the deepest, target, and evict fast once are written)


### What we need
- ORAM algorithm: 
    - access() -> pseudocode above
    - read & remove function
    - new random label generating (see Position Map that requires new label for a block)
    - eviction() main method & choice of the paths (deterministic)
        - EvictOnceFast() takes 3 things we still need to do:
            - depth: vector where depth[i] = largest blockDepth in that level (how far the block that can go the deepest, can actually go)
            - blockDepth[i][j]: 2D vector/matrix i guess => per each slot, how deep down can the block in slot j for level i go  on the eviction path 
            - hasEmpty[i] vector: yes/no for does level i has one empty slot at least? 
        => these need to be supplied by something, I assumed Circuit ORAM can do that
    - program itself -> loads the table into circ oram tree, runs reads and writes, measures the benchmarks (data, time)

Both A and B are the clients -> they are the computing parties (not server-client scheme). ORAM structure uses all the DS above to store the data that neither can read (main file should initialize that before doing the reads/writes). 

Garbled circuits come in wherever we use the operations on secrets. For example in Position Map -> there is a method that assigns a new label. That is done via garbled circuit computation using the operators etc. from EMP. 

#### Access(op) -taken from paper
op = ("read", index) or op = ("write", index, data*)

```bash
1: label := PositionMap[idx]  //look up the leaf the block is assigned to (its label)
2: {idx||label||data} := ReadAndRm(idx, label) //reads from stash -> leaf & takes the block out
3: PositionMap[idx] := UniformRandom(0 ... N − 1) //gives block new random label ( aka shuffle)
4: If op is "read": data* := data //for read -> put back old data, for write -> put back new data
5: stash.add({idx||PositionMap[idx]||data*}) //put the accessed block in stash
6: Evict() //do eviction on 2 paths (push blocks down to leaves to make space at top)
7: Return data //return the accessed data

```

## Installating the setup for this
### EMP

0. Get the Ubuntu through Windows Powershell (run as admin)
```powershell
wsl --install
wsl --install Ubuntu
```

The rest will need to happen in a Ubuntu terminal, so opene that and continue. 
1. Install what EMP needs

```bash
cd ~
sudo apt update && sudo apt upgrade -y
sudo apt install -y build-essential cmake git libssl-dev

```

2. Make a folder for emp

```bash
mkdir -p ~/dev/emp && cd ~/dev/emp
```

3. Clone the EMP base library

```bash
git clone https://github.com/emp-toolkit/emp-tool.git
cd emp-tool
cmake -S . -B build -DEMP_TOOL_BUILD_TESTS=OFF
cmake --build build -j4
sudo cmake --install build

```


4. Clone the OT 
```bash
cd ~/dev/emp
git clone https://github.com/emp-toolkit/emp-ot.git
cd emp-ot
cmake -S . -B build -DEMP_OT_BUILD_TESTS=OFF
cmake --build build -j4
sudo cmake --install build

```

5. Clone the 2P protocol for the code 
```bash

cd ~/dev/emp
git clone https://github.com/emp-toolkit/emp-sh2pc.git
cd emp-sh2pc
cmake -S . -B build
cmake --build build --target test_bit -j4
sudo cmake --install build
```

6. Check
```bash
cd ~/dev/emp/emp-sh2pc
./run ./build/test_bit
```

### Set up our project and run in VS Code

1. Clone our repo
```bash
mkdir -p ~/dev && cd ~/dev
git clone <our repo URL>
cd oram-mpc
git switch circuit-baseline
```
2. Open it in VS Code
In VS Code on you laptop -> install WSL extension from Microsoft. 
In Ubuntu terminal: 

```bash
cd ~/dev/oram-mpc
code .
```

In the bottom left, it should say WSL: Ubuntu.
In this window, install the C/C++ extension if you don't have it yet. 

3. C++ config in VS Code
Make sure your C++ standard is c++20. Do it through Ctrl+Shift+P -> C/C++ Edit Configurations (UI) and then reload the window with Ctrl+Shift+P -> Developer: Reload Window. 



### The old things for MpyC 
NOTE: I don't know how all o the installs, and benchmarking & networkng stuff will work with the c++ oram now. THis needs to be revisited. 

Those unit vectors as well as secure data typec come from mpyc. To install:
```bash
pip install mpyc
```

and to run evetyrhing I would recommend
```bash
pip install -r requirements.txt
```

We use table full_table.csv with size of 2^24 of entries:

- BSN: 9 digit Dutch citizen service number 
- blood_type:  as one of 8 types
- blood_code: integer encoding the blood type (secint can't hold strings)

## Running the simulation
NEEDS TO BE TESTED & WRITTEN HERE

## Benchmarking
CHECK IF AND HOW THIS WORKS WITH THE NEW ORAM

`benchmark.py` measures every operation (setup, lookup/write by index, lookup/write by key)
on tables of growing size. Each table is the first n rows of `full_table.csv`, with
n = 1, 10, 100, ..., 10^max-exp.

Make sure the real CSV is there (it is stored with Git LFS):
```bash
git lfs pull
```

Run all three parties in one terminal (parties 1 and 2 are spawned automatically):
```bash
python benchmark.py -M3 --max-exp 3
```

Useful options:

| option | meaning | default |
|---|---|---|
| `--max-exp k` | sizes 10^0 .. 10^k | 3 |
| `--sizes 16 32 64` | explicit sizes, overrides `--max-exp` | |
| `--ops lookup_by_key ...` | only run these operations | all four |
| `--repeat r` | runs per operation, median time is reported | 3 |
| `--seed s` | seed for which rows are queried and what is written | 1 |
| `--no-memory` | skip memory tracking (it slows Python down, so times are more accurate) | |
| `--csv results.csv` | save the results as CSV, for scripts and `plot.py` | |
| `--md results.md` | save a readable Markdown report | |
| `--table file.csv` | another table with `bsn` and `blood_code` columns | `full_table.csv` |

Example, saving results for sizes up to 10 000:
```bash
python benchmark.py -M3 --max-exp 4 --no-memory --csv results/results.csv --md results/results.md
```

### Output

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

Key operations do n secure comparisons, so they get slow fast: about 1 s at n = 1000 on one
machine (more with memory tracking on), roughly 10x more per step. Start small and raise
`--max-exp` step by step.

### Plots

`plot.py` turns one or more result CSVs into charts (log-log, cost against n):
```bash
python plot.py results/results.csv                      # writes plots/*.png
python plot.py results/local.csv results/wan.csv --out plots    # compare up to 4 runs
```

It writes one PNG per metric (`time_ms.png`, `sent_kib.png`, `rounds.png`, `peak_kib.png`)
and `overview.png` with all of them. Colour and marker show the operation, line style shows
the run (the CSV file name), so name the files after what differs, e.g. the network setting.
The memory chart is skipped when the run used `--no-memory`.

## Network emulation
CHECK IF AND HOW THIS WORKS WITH NEW ORAM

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
sudo .venv/bin/python -m network.launcher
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

## Testing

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

## Reset and teardown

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

