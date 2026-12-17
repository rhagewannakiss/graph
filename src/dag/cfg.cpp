#include "dag/cfg.hpp"

#include <cerrno>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace graph {

Cfg::Cfg(const char* path) {
    if (path == nullptr) {
        throw std::runtime_error("Input file path must not be null");
    }
    source_ = path;
    std::ifstream input(path);

    if (!input) {
        throw std::runtime_error(std::string("Cannot open input file: ") + path);
    }

    std::string line;
    size_t line_number = 0;
    while (std::getline(input, line)) {
        line_number++;
        std::istringstream row(line);
        std::string token;

        if (!(row >> token)) {
            continue;
        }

        Node from = ReadNode(token, line_number);
        while (row >> token) {
            Node to = ReadNode(token, line_number);
            AddEdge(from, to);
        }
    }
    if (input.bad() || !input.eof()) {
        throw std::runtime_error(std::string("Cannot read input file: ") + path);
    }
    AddStartAndEnd();
    order_ = TopologicalSort();
}

Cfg::Node Cfg::ReadNode(const std::string& token, size_t line_number) {
    char* end = nullptr;
    errno = 0;
    long long number = std::strtoll(token.c_str(), &end, 10);

    if (errno == ERANGE) {
        throw std::runtime_error("Node number out of range on line " + std::to_string(line_number));
    }
    if (end == token.c_str() || end != token.c_str() + token.size()) {
        throw std::runtime_error("Invalid node number on line " + std::to_string(line_number));
    }

    std::string name = std::to_string(number);
    for (Node node = 0; node < names_.size(); node++) {
        if (names_[node] == name) {
            return node;
        }
    }
    return AddNode(name);
}

void Cfg::AddStartAndEnd() {
    const Node count = names_.size();
    std::vector<unsigned char> has_predecessor(count, 0);

    for (Node from = 0; from < count; from++) {
        for (size_t i = 0; i < edges_[from].size(); i++) {
            has_predecessor[edges_[from][i]] = 1;
        }
    }
    const Node start = AddNode("Start");
    const Node end = AddNode("End");

    for (Node node = 0; node < count; node++) {
        if (has_predecessor[node] == 0) {
            AddEdge(start, node);
        }
        if (edges_[node].empty()) {
            AddEdge(node, end);
        }
    }
    if (count == 0) {
        AddEdge(start, end);
    }
}

std::vector<std::string> Cfg::TopologicalOrder() const {
    std::vector<std::string> names;

    for (size_t i = 0; i < order_.size(); i++) {
        Node node = order_[i];
        names.push_back(names_[node]);
    }
    return names;
}

Dag Cfg::BuildIDomTree() const {
    return BuildDominatorTree(order_);
}

Dag Cfg::BuildPostDomTree() const {
    return BuildPostDominatorTree(order_);
}

} // namespace graph
