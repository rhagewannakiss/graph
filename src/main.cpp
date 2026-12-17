#include <cstddef>
#include <exception>
#include <iostream>
#include <string>
#include <vector>

#include "dag/cfg.hpp"
#include "dag/dag.hpp"

int main(const int argc, const char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: graph <input-file>\n";
        return 1;
    }

    try {
        graph::Cfg cfg(argv[1]);
        cfg.DotDump("results/graph.dot", "Control-flow graph");

        graph::Dag idom_tree = cfg.BuildIDomTree();
        idom_tree.DotDump("results/idom_tree.dot", "Immediate dominator tree");

        graph::Dag postdom_tree = cfg.BuildPostDomTree();
        postdom_tree.DotDump("results/postdom_tree.dot", "Postdominator tree");

        std::cout << "Topological order:";
        std::vector<std::string> order = cfg.TopologicalOrder();

        for (size_t i = 0; i < order.size(); i++) {
            std::cout << ' ' << order[i];
        }
        std::cout << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
