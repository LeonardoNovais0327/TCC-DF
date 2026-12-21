# Fault-Tolerant Failure Detection and Leader Election for 3D FANETs

This repository contains discrete-event simulations in C for failure detection, leader election, and graph connectivity in 3D Flying Ad-Hoc Networks (FANETs).

## Problem

Unmanned Aerial Vehicles (UAVs) in a 3D FANET communicate over wireless links with a limited range.
Nodes can crash or recover during operation.
A node crash can partition the network graph and interrupt communication with the active leader.
The remaining nodes must detect state changes over multi-hop paths, elect one leader, and restore connectivity in 3D space.

## Approach and Tech Stack

The project uses C, GNU Make, and the SMPL discrete-event simulation library (C Version 1.10).
It implements a graph-based failure detector with leader election alongside two classical baseline algorithms.

### Core Algorithms

- **3D Graph Failure Detector and Leader Election (`df.c`, `df.h`):**
  - Models 8 UAV nodes in a 3D cube with coordinates `(x, y, z)` in `{0, 10}` and a communication range of `25` units.
  - Calculates 3D Euclidean distances between nodes and converts distance into message latency.
  - Propagates heartbeats across the graph with breadth-first search every `4.0` time units.
  - Adapts per-node timeouts (initial `4.0` units, increment `4.0` units) when a false suspicion occurs.
  - Elects the non-suspected process with the lowest incarnation counter and breaks ties by the lowest node identifier.
  - Checks connectivity from the leader with depth-first search and reconnects isolated nodes within range.
  - Recalculates 3D node positions toward the midpoint of a failed node while preventing coordinate collisions.
- **VCube (`vcube.c`, `vcube.h`, `cis.c`, `node_set.h`):** Hierarchical hypercube failure detector for `2^s` processes.
- **VRing (`vring.c`, `vring.h`):** Virtual ring failure detector for `N` processes.

### Core Repository Structure

| Path | Purpose |
| --- | --- |
| `df.c`, `df.h` | 3D FANET failure detector, leader election, and graph reconnection simulator |
| `vcube.c`, `vcube.h`, `cis.c`, `node_set.h` | VCube baseline failure detector and `C(i,s)` cluster computation |
| `vring.c`, `vring.h` | VRing baseline failure detector |
| `smpl.c`, `smpl.h`, `rand.c` | SMPL discrete-event simulation engine and random number generator |
| `hipercubo.c`, `cisj.c`, `tempo.c` | Auxiliary hypercube, `C(i,s)`, and SMPL starter programs |
| `makefile` | Build rules for Linux GCC |
| `testes/metricas.xlsx` | Recorded 10-run benchmark metrics |

## Evaluation Results

The repository stores quantitative evaluation results in `testes/metricas.xlsx`.
Each configuration ran 10 times for `1000.0` simulation time units (`udt`).
The graph detector benchmarks evaluated three 5-node topologies: line (`Topologia 1`), star (`Topologia 2`), and ring (`Topologia 3`).

### Graph Failure Detector (10-Run Averages, 5 Nodes, 1000.0 udt)

| Topology | Completed Events | Mean Event Detection | Leader Consensus Losses | Mean Leader Consensus | Graph Disconnections | Mean Reconnection |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Topology 1 (Line) | 58.8 | 6.99 udt | 25.7 | 7.76 udt | 3.4 | 10.70 udt |
| Topology 2 (Star) | 58.3 | 7.13 udt | 27.6 | 8.60 udt | 4.2 | 12.13 udt |
| Topology 3 (Ring) | 63.3 | 6.59 udt | 27.3 | 7.77 udt | 3.8 | 10.23 udt |

### Baseline Detectors (10-Run Averages, 1000.0 udt)

| Algorithm | Completed Events | Mean Event Detection | Mean Detection Latency (Rounds) |
| --- | ---: | ---: | ---: |
| VCube (`d=2`, 4 nodes) | 86.2 | 2.77 udt | 1.1830 |
| VCube (`d=3`, 8 nodes) | 92.3 | 4.02 udt | 1.5406 |
| VRing (`p=5`, 5 nodes) | 82.1 | 5.31 udt | 1.9049 |

Note: The repository does not include saved benchmark tables for the 8-node 3D cube topology in `df.c`.
When you run `df`, the program prints per-run averages for event detection, leader consensus, graph reconnection, and failure counts over `400.0` time units.

## How to Run

### Prerequisites

- A C compiler (`gcc` or `clang`)
- GNU Make (`make`) on Linux

### Build and Run on Linux

1. Compile the simulator target that you want to run.

```bash
make df
make vcube
make vring
```

2. Run the compiled binary with its required parameter.

```bash
./df
./vcube 3
./vring 5
```

### Build and Run on macOS or Modern Clang

If your toolchain rejects `-Bstatic` or K&R C syntax in `rand.c`, compile the source files directly.

1. Compile the shared SMPL object files.

```bash
cc -Wno-implicit-int -Wno-implicit-function-declaration -c rand.c
cc -c smpl.c
cc -c cis.c
```

2. Build and run the 3D FANET simulator (`df`).

```bash
cc -D_FORTIFY_SOURCE=0 df.c smpl.o rand.o -lm -o df
./df
```

3. Build and run the VCube or VRing baseline simulator.

```bash
cc vcube.c smpl.o rand.o cis.o -lm -o vcube
./vcube 3

cc vring.c smpl.o rand.o -lm -o vring
./vring 5
```

Note: `df.c` requires `-D_FORTIFY_SOURCE=0` on macOS because `memset(fa_name, '\0', 10)` exceeds the 5-byte `fa_name` buffer.

## Context

This project is an undergraduate thesis (TCC) for the B.Sc. in Computer Science at PUC Minas.
