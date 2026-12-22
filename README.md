# MCL — Markov Clustering in C++

A from-scratch implementation of the [Markov Cluster algorithm](https://micans.org/mcl/)
(van Dongen, 2000) for finding clusters in large sparse graphs, using only the C++17
standard library. A small Python script renders the result as an image.

## How it works

The graph is stored as a sparse adjacency list in which each node's outgoing edge weights
are normalized to sum to 1. That makes it a random-walk transition matrix. Each iteration then:

1. **Expand:** square the matrix, i.e. follow every two-step path `i → k → j` and add up the weights.
   This spreads flow through dense regions of the graph.
2. **Inflate:** raise every weight to the power `r` and renormalize. Strong edges get stronger
   and weak ones fade, which splits flow apart at the boundaries between clusters.
3. **Prune:** drop weights below a threshold and keep only the top-`k` edges per node. This keeps
   the matrix sparse, so iterations stay cheap on big graphs.

Iteration stops once the total edge count changes by less than 0.05% between rounds.
The nodes that end up holding all of their own flow (self-loop ≈ 1) and that other nodes
flow into are the cluster **attractors** (written out as "supernodes").

## Quick start

### Native (needs g++ or clang with C++17, plus make)

```sh
git clone https://github.com/nalahaideb/MCL.git
cd MCL
make
./mcl data/fb_ntwk.txt
```

Results are written to `out/`.

To also render a picture, run `pip install -r requirements.txt`, then `make demo`.

### Docker (no local toolchain needed)

```sh
docker build -t mcl .
docker run --rm -v "$PWD/out:/app/out" mcl
```

This clusters the sample graph and writes `out/supernodes.txt`, `out/converged.txt` and
`out/graph.png`. To run a different input or different parameters, override the command:

```sh
docker run --rm -v "$PWD/out:/app/out" mcl make demo INPUT=data/fb_ntwk_mini.txt ARGS="-r 2"
```

To run your own file, mount it as well, e.g. add `-v "$PWD/my_graph.txt:/app/data/my_graph.txt"`
and pass `INPUT=data/my_graph.txt`.

Podman works the same way. On SELinux systems, add `:Z` to the volume, e.g. `-v "$PWD/out:/app/out:Z"`.

## Usage

```
mcl <edge_list> [options]

  -r <float>    inflation exponent            (default 1.15)
  -t <float>    prune weights below this      (default 1e-05)
  -k <int>      keep top-k edges per node     (default 20)
  -o <dir>      output directory              (default out)
```

- **`-r`** sets cluster granularity. Higher values give more, smaller clusters, and too low a value
  never separates anything. Small graphs usually need `-r 1.5` to `2` or more (the 28-edge
  `fb_ntwk_mini.txt` gives no clusters at the default but one at `-r 2`). Large sparse graphs
  cluster well near the default.
- **`-t` and `-k`** trade accuracy for speed and memory.

Make targets: `make`, `make run INPUT=... ARGS="-r 2"`, `make viz`, `make demo`,
`make debug` (AddressSanitizer + UBSan build) and `make clean`.

## Input format

A plain-text edge list with one directed edge per line:

```
# comments starting with '#' or '%' are ignored
from_id  to_id  [weight]
```

Columns may be separated by spaces or tabs. Node IDs are non-negative integers and don't
need to be contiguous. The weight is optional and defaults to `1.0`. Most
[SNAP datasets](https://snap.stanford.edu/data/) load without changes.
For an undirected graph, list each edge in both directions.

## Output

| File | Contents |
|---|---|
| `out/supernodes.txt` | `node_id share`: one line per cluster attractor (up to 500). `share` is that attractor's fraction of all nodes flowing into attractors. |
| `out/converged.txt` | `from to weight`: the converged flow matrix (self-loops omitted). Each node's edges show which attractor(s) it flows to. |
| `out/graph.png` | (from `make viz`) attractors in green, member nodes in orange, edges in blue |

## Sample data

| File | Nodes | Edges |
|---|---|---|
| `data/fb_ntwk_mini.txt` | 7 | 28 |
| `data/fb_ntwk.txt` | 1,062 | 9,544 |

Larger test graphs: [SNAP](https://snap.stanford.edu/data/) (e.g. `com-dblp`, `amazon0302`, `wiki-Talk`).

## Layout

```
src/mcl.h, src/mcl.cpp    graph structure, expand/inflate/prune loop, file I/O
src/main.cpp              command-line entry point
scripts/visualize.py      datashader renderer
data/                     sample graphs
```
