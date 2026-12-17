#include "dag/dag.hpp"

#include <fstream>
#include <iomanip>
#include <stdexcept>

namespace graph {

Dag::Node Dag::AddNode(const std::string& name) {
    names_.push_back(name);
    edges_.emplace_back();
    return names_.size() - 1;
}

void Dag::AddEdge(Node from, Node to) {
    for (size_t i = 0; i < edges_[from].size(); i++) {
        if (edges_[from][i] == to) {
            return;
        }
    }
    edges_[from].push_back(to);
}

Dag Dag::Reverse() const {
    Dag reversed;
    reversed.names_ = names_;
    reversed.edges_.resize(names_.size());
    reversed.source_ = source_;

    for (Node from = 0; from < edges_.size(); from++) {
        for (size_t i = 0; i < edges_[from].size(); i++) {
            Node to = edges_[from][i];
            reversed.edges_[to].push_back(from);
        }
    }
    return reversed;
}

std::vector<Dag::Node> Dag::TopologicalSort() const {
    std::vector<size_t> indegree(names_.size(), 0);

    for (Node from = 0; from < edges_.size(); from++) {
        for (size_t i = 0; i < edges_[from].size(); i++) {
            indegree[edges_[from][i]]++;
        }
    }

    std::vector<Node> order;
    for (Node node = 0; node < indegree.size(); node++) {
        if (indegree[node] == 0) {
            order.push_back(node);
        }
    }

    for (size_t head = 0; head < order.size(); head++) {
        Node node = order[head];

        for (size_t i = 0; i < edges_[node].size(); i++) {
            Node successor = edges_[node][i];
            indegree[successor]--;

            if (indegree[successor] == 0) {
                order.push_back(successor);
            }
        }
    }
    if (order.size() != names_.size()) {
        throw std::runtime_error("Graph contains a cycle");
    }
    return order;
}

Dag Dag::BuildDominatorTree(const std::vector<Node>& order) const {
    const Node count = names_.size();
    const Dag reversed = Reverse();

    std::vector<std::vector<unsigned char>> dominators(count, std::vector<unsigned char>(count, 0));

    Dag tree;

    tree.names_ = names_;
    tree.edges_.resize(names_.size());
    tree.source_ = source_;

    for (size_t position = 0; position < order.size(); position++) {
        Node node = order[position];

        const std::vector<Node>& predecessors = reversed.edges_[node];
        std::vector<unsigned char>& current = dominators[node];

        if (!predecessors.empty()) {
            current = dominators[predecessors[0]];

            for (size_t i = 1; i < predecessors.size(); i++) {
                Node predecessor = predecessors[i];

                for (Node candidate = 0; candidate < count; candidate++) {
                    if (dominators[predecessor][candidate] == 0) {
                        current[candidate] = 0;
                    }
                }
            }
        }

        for (size_t i = position; i > 0; --i) {
            Node parent = order[i - 1];

            if (current[parent] != 0) {
                tree.AddEdge(parent, node);
                break;
            }
        }
        current[node] = 1;
    }
    return tree;
}

Dag Dag::BuildPostDominatorTree(const std::vector<Node>& order) const {
    std::vector<Node> reversed_order{order.rbegin(), order.rend()};
    return Reverse().BuildDominatorTree(reversed_order);
}

void Dag::DotDump(const char* path, const std::string& title) const {
    if (path == nullptr) {
        throw std::runtime_error("Output file path must not be null");
    }
    if (!source_.empty() && source_ == path) {
        throw std::runtime_error(std::string("Output would overwrite the input file: ") + path);
    }

    std::ofstream output(path);
    if (!output) {
        throw std::runtime_error(std::string("Cannot open output file: ") + path);
    }

    output << "digraph {\n";

    output << "    graph [ label=" << std::quoted(title) << ", labelloc=\"t\" ];\n";
    output << "    node [ shape=\"box\" ];\n";

    for (Node node = 0; node < names_.size(); node++) {
        output << "    " << '"' << names_[node] << '"';

        if (names_[node] == "Start") {
            output << " [ style=\"filled\", fillcolor=\"#dcfce7\" ]";
        } else if (names_[node] == "End") {
            output << " [ style=\"filled\", fillcolor=\"#ffedd5\" ]";
        } else {
            output << " [ style=\"rounded\" ]";
        }
        output << ";\n";
        for (Node successor: edges_[node]) {
            output << "    " << '"' << names_[node] << '"'
                   << " -> " << '"' << names_[successor] << '"' << ";\n";
        }
    }

    output << "}\n";

    output.close();

    if (!output) {
        throw std::runtime_error(std::string("Cannot write output file: ") + path);
    }
}

} // namespace graph
