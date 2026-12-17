#ifndef CFG_HPP_
#define CFG_HPP_

#include <string>
#include <vector>

#include "dag/dag.hpp"

namespace graph {

class Cfg : public Dag {
  public:
    explicit Cfg(const char* path);

    std::vector<std::string> TopologicalOrder() const;
    Dag BuildIDomTree() const;
    Dag BuildPostDomTree() const;

  private:
    Node ReadNode(const std::string& token, size_t line_number);
    void AddStartAndEnd();

    std::vector<Node> order_;
};

} // namespace graph

#endif // CFG_HPP_
