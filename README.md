# ***Graph***

> *Assignment for the course "Theory and Practice of Compiler Development" DREC 25/26*

### Description

Reads a directed graph from adjacency lists, adds Start and End nodes, checks for cycles, and builds a topological order, dominator tree, and postdominator tree.

Each input line contains a node number followed by its successors, separated by whitespace.

The topological order is printed to the terminal. The graph and both trees are saved in Graphviz format as `graph.dot`, `idom_tree.dot`, and `postdom_tree.dot` in `results/`.

### Requirements

- C++20
- CMake 3.21+
- Google Test
- Graphviz

### Installation:

```sh
git clone git@github.com:rhagewannakiss/graph.git
cd graph
```

### Build:

```sh
make compile                # Build
make run                    # Run and save DOT files in results/
make run INPUT=my.graph
make render                 # Generate SVG images in images/
make view                   # Generate and open the graph and both trees
make test                   # Build and run tests
make clean                  # Clean build outputs and generated DOT/SVG files
make help                   # Show commands
```

Run `make compile` after code changes, then `make run` or `make view`.

### Usage:

```sh
mkdir -p results
./build/Release/src/graph examples/example.graph
```

An example is in `examples/`.

### Visualization:

Use `make render` to save all three SVG images in `images/`, or `make view` to also open them. To render an existing DOT file manually:

```sh
mkdir -p images
dot -Tsvg results/graph.dot -o images/graph.svg
```

`make view` uses `xdg-open` by default; set `VIEWER` to another viewer if needed.
