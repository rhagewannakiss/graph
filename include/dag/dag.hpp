#ifndef DAG_HPP_
#define DAG_HPP_

#include <cstddef>
#include <string>
#include <vector>

namespace graph {

class Dag {
  public:
    void DotDump(const char* path, const std::string& title = "Graph") const;

  protected:
    using Node = size_t;

    Node AddNode(const std::string& name);
    void AddEdge(Node from, Node to);
    std::vector<Node> TopologicalSort() const;
    Dag BuildDominatorTree(const std::vector<Node>& order) const;
    Dag BuildPostDominatorTree(const std::vector<Node>& order) const;

    std::vector<std::string> names_;
    std::vector<std::vector<Node>> edges_;
    std::string source_;

  private:
    Dag Reverse() const;
};

} // namespace graph

#endif // DAG_HPP_
