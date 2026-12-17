.DEFAULT_GOAL := compile
MAKEFLAGS += --no-print-directory

BUILD_TYPE ?= Release
BUILD_DIR ?= build/$(BUILD_TYPE)
JOBS ?= 2
INPUT ?= examples/example.graph
VIEWER ?= xdg-open

.PHONY: all configure compile build debug release test run render view clean help

all: compile

build: compile

configure:
	cmake -S . -B "$(BUILD_DIR)" -DCMAKE_BUILD_TYPE="$(BUILD_TYPE)" -DBUILD_TESTING=ON

compile: configure
	cmake --build "$(BUILD_DIR)" --parallel "$(JOBS)"

debug:
	$(MAKE) compile BUILD_TYPE=Debug

release:
	$(MAKE) compile BUILD_TYPE=Release

test: compile
	ctest --test-dir "$(BUILD_DIR)" --output-on-failure

run:
	@test -x "$(BUILD_DIR)/src/graph" || { printf '%s\n' 'Run make compile first with the same BUILD_TYPE and BUILD_DIR.' >&2; exit 1; }
	mkdir -p results
	"$(BUILD_DIR)/src/graph" "$(INPUT)"

render: run
	@command -v dot >/dev/null || { printf '%s\n' 'Install Graphviz to generate SVG files.' >&2; exit 1; }
	mkdir -p images
	dot -Tsvg results/graph.dot -o images/graph.svg
	dot -Tsvg results/idom_tree.dot -o images/idom_tree.svg
	dot -Tsvg results/postdom_tree.dot -o images/postdom_tree.svg

view: render
	@command -v "$(VIEWER)" >/dev/null || { printf '%s\n' 'Viewer not found. Set VIEWER to a viewer executable, or use make render.' >&2; exit 1; }
	"$(VIEWER)" images/graph.svg
	"$(VIEWER)" images/idom_tree.svg
	"$(VIEWER)" images/postdom_tree.svg

clean:
	@if [ -f "$(BUILD_DIR)/CMakeCache.txt" ]; then \
	    cmake --build "$(BUILD_DIR)" --target clean; \
	fi
	@rm -f -- graph.dot idom_tree.dot postdom_tree.dot graph.svg idom_tree.svg postdom_tree.svg
	@rm -f -- results/graph.dot results/idom_tree.dot results/postdom_tree.dot
	@rm -f -- images/graph.svg images/idom_tree.svg images/postdom_tree.svg
	@printf '%s\n' 'Clean complete'

help:
	@printf '%s\n' \
	    'make                  Build the project (Release by default)' \
	    'make compile          Build the project explicitly' \
	    'make debug            Build with debug information and sanitizers' \
	    'make release          Build with optimizations' \
	    'make test             Build and run all tests' \
	    'make run              Run the program and save DOT files in results/' \
	    'make render           Run the program and generate SVG files in images/' \
	    'make view             Generate and open the graph and both trees' \
	    'make clean            Clean build outputs and generated DOT/SVG files' \
	    'make run INPUT=path/to/input.graph' \
	    'Options: BUILD_TYPE, BUILD_DIR, JOBS (default: 2), INPUT, VIEWER'
