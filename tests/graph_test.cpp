#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include <unistd.h>

#include <gtest/gtest.h>

#include "dag/cfg.hpp"
#include "dag/dag.hpp"

namespace {

class GraphTest : public testing::Test {
  protected:
    void SetUp() override {
        const char* temporary = std::getenv("TMPDIR");
        if (temporary == nullptr || temporary[0] == '\0') {
            temporary = "/tmp";
        }
        std::string pattern = std::string(temporary) + "/graph-tests-XXXXXX";
        char* directory = mkdtemp(pattern.data());
        ASSERT_NE(directory, nullptr);
        directory_ = directory;
        input_ = directory_ + "/input.graph";
    }

    void TearDown() override {
        if (!directory_.empty()) {
            for (const char* name : {"input.graph", "graph.dot"}) {
                const std::string path = directory_ + "/" + name;
                if (std::remove(path.c_str()) != 0) {
                    EXPECT_EQ(errno, ENOENT) << path << ": " << std::strerror(errno);
                }
            }
            EXPECT_EQ(rmdir(directory_.c_str()), 0) << std::strerror(errno);
        }
    }

    void WriteInput(const std::string& content) {
        std::ofstream output(input_);
        ASSERT_TRUE(output.is_open());
        output << content;
        output.close();
        ASSERT_TRUE(output.good());
    }

    void CheckGraph(const graph::Dag& graph, std::vector<std::string> expected_nodes,
                    std::vector<std::string> expected_edges) {
        const std::string path = directory_ + "/graph.dot";
        graph.DotDump(path.c_str());
        std::ifstream input(path);
        ASSERT_TRUE(input.is_open());

        std::vector<std::string> nodes;
        std::vector<std::string> edges;
        std::string line;
        ASSERT_TRUE(static_cast<bool>(std::getline(input, line)));
        ASSERT_EQ(line, "digraph {");
        while (std::getline(input, line) && line != "}") {
            std::istringstream row(line);
            row >> std::ws;
            if (row.peek() != '"') {
                continue; // Skip graph and node appearance settings.
            }
            std::string from;
            std::string token;
            ASSERT_TRUE(static_cast<bool>(row >> std::quoted(from) >> token));
            if (token == "->") {
                std::string to;
                ASSERT_TRUE(static_cast<bool>(row >> std::quoted(to)));
                edges.push_back(from + " -> " + to);
            } else {
                nodes.push_back(from);
            }
        }
        ASSERT_EQ(line, "}");

        // The order of nodes and edges in a DOT file does not matter.
        std::sort(nodes.begin(), nodes.end());
        std::sort(expected_nodes.begin(), expected_nodes.end());
        std::sort(edges.begin(), edges.end());
        std::sort(expected_edges.begin(), expected_edges.end());
        EXPECT_EQ(nodes, expected_nodes);
        EXPECT_EQ(edges, expected_edges);
    }

    void CheckResult(const std::string& content, const std::vector<std::string>& order,
                     const std::vector<std::string>& edges,
                     const std::vector<std::string>& idom_edges,
                     const std::vector<std::string>& postdom_edges) {
        ASSERT_NO_FATAL_FAILURE(WriteInput(content));
        graph::Cfg cfg(input_.c_str());
        EXPECT_EQ(cfg.TopologicalOrder(), order);
        {
            SCOPED_TRACE("Graph");
            CheckGraph(cfg, order, edges);
        }
        {
            SCOPED_TRACE("Dominator tree");
            CheckGraph(cfg.BuildIDomTree(), order, idom_edges);
        }
        {
            SCOPED_TRACE("Postdominator tree");
            CheckGraph(cfg.BuildPostDomTree(), order, postdom_edges);
        }
    }

    void CheckInvalid(const std::string& content, const char* message) {
        ASSERT_NO_FATAL_FAILURE(WriteInput(content));
        try {
            graph::Cfg cfg(input_.c_str());
            FAIL() << "Expected an input error";
        } catch (const std::runtime_error& error) {
            EXPECT_NE(std::string(error.what()).find(message), std::string::npos) << error.what();
        }
    }

    std::string directory_;
    std::string input_;
};

// Each example lists the topological order, graph edges, dominator edges,
// and postdominator edges. Expected trees are written out by hand.
TEST_F(GraphTest, AssignmentExample) {
    CheckResult("3 5 7 2\n5 9\n7 9\n",
        {"Start", "3", "5", "7", "2", "9", "End"},
        {"Start -> 3", "3 -> 5", "3 -> 7", "3 -> 2", "5 -> 9", "7 -> 9", "2 -> End", "9 -> End"},
        {"Start -> 3", "3 -> 5", "3 -> 7", "3 -> 2", "3 -> 9", "3 -> End"},
        {"3 -> Start", "End -> 3", "9 -> 5", "9 -> 7", "End -> 2", "End -> 9"});
}

TEST_F(GraphTest, EmptyGraph) {
    for (const char* content : {"", "\n \t\r\n"}) {
        CheckResult(content, {"Start", "End"},
            {"Start -> End"}, {"Start -> End"}, {"End -> Start"});
    }
}

TEST_F(GraphTest, SingleNode) {
    CheckResult("7", {"Start", "7", "End"},
        {"Start -> 7", "7 -> End"},
        {"Start -> 7", "7 -> End"},
        {"End -> 7", "7 -> Start"});
}

TEST_F(GraphTest, Chain) {
    for (const char* content : {"3 2\n2 1", "2 1\n3 2"}) {
        CheckResult(content, {"Start", "3", "2", "1", "End"},
            {"Start -> 3", "3 -> 2", "2 -> 1", "1 -> End"},
            {"Start -> 3", "3 -> 2", "2 -> 1", "1 -> End"},
            {"End -> 1", "1 -> 2", "2 -> 3", "3 -> Start"});
    }
}

TEST_F(GraphTest, Diamond) {
    CheckResult("1 2 3\n2 4\n3 4", {"Start", "1", "2", "3", "4", "End"},
        {"Start -> 1", "1 -> 2", "1 -> 3", "2 -> 4", "3 -> 4", "4 -> End"},
        {"Start -> 1", "1 -> 2", "1 -> 3", "1 -> 4", "4 -> End"},
        {"1 -> Start", "4 -> 1", "4 -> 2", "4 -> 3", "End -> 4"});
}

TEST_F(GraphTest, ConsecutiveBranches) {
    CheckResult("1 2 3\n2 4\n3 4\n4 5 6\n5 7\n6 7",
        {"Start", "1", "2", "3", "4", "5", "6", "7", "End"},
        {"Start -> 1", "1 -> 2", "1 -> 3", "2 -> 4", "3 -> 4",
         "4 -> 5", "4 -> 6", "5 -> 7", "6 -> 7", "7 -> End"},
        {"Start -> 1", "1 -> 2", "1 -> 3", "1 -> 4", "4 -> 5", "4 -> 6", "4 -> 7", "7 -> End"},
        {"1 -> Start", "4 -> 1", "4 -> 2", "4 -> 3", "7 -> 4", "7 -> 5", "7 -> 6", "End -> 7"});
}

TEST_F(GraphTest, DisconnectedComponents) {
    CheckResult("1 2\n3 4\n5", {"Start", "1", "3", "5", "2", "4", "End"},
        {"Start -> 1", "Start -> 3", "Start -> 5", "1 -> 2", "3 -> 4", "2 -> End", "4 -> End", "5 -> End"},
        {"Start -> 1", "Start -> 3", "Start -> 5", "1 -> 2", "3 -> 4", "Start -> End"},
        {"2 -> 1", "4 -> 3", "End -> 2", "End -> 4", "End -> 5", "End -> Start"});
}

TEST_F(GraphTest, DuplicateEdgesAndWhitespace) {
    CheckResult("\n1 2\t2\r\n1 3\r\n2 3\r\n4", {"Start", "1", "4", "2", "3", "End"},
        {"Start -> 1", "Start -> 4", "1 -> 2", "1 -> 3", "2 -> 3", "3 -> End", "4 -> End"},
        {"Start -> 1", "Start -> 4", "1 -> 2", "1 -> 3", "Start -> End"},
        {"3 -> 1", "3 -> 2", "End -> 3", "End -> 4", "End -> Start"});
}

TEST_F(GraphTest, IntegerLimits) {
    const std::string low = "-9223372036854775808";
    const std::string high = "9223372036854775807";
    const std::vector<std::string> edges = {"Start -> " + low, low + " -> " + high, high + " -> End"};
    CheckResult(low + "\t" + high, {"Start", low, high, "End"}, edges, edges,
        {"End -> " + high, high + " -> " + low, low + " -> Start"});
}

TEST_F(GraphTest, Cycles) {
    for (const char* content : {"1 1", "+0 -0", "1 2\n2 1", "1 2\n3 4\n4 3", "1 2\n2 3\n3 2 4"}) {
        SCOPED_TRACE(content);
        CheckInvalid(content, "cycle");
    }
}

TEST_F(GraphTest, InvalidNumbers) {
    for (const char* content : {"1 x", "1 2x", "1 1.5", "1 +", "1,2",
                               "1 9223372036854775808", "-9223372036854775809"}) {
        SCOPED_TRACE(content);
        CheckInvalid(content, "line 1");
    }
    CheckInvalid("1 2\n3 x", "line 2");
    CheckInvalid(std::string("1 2\0x", 5), "line 1");
}

TEST_F(GraphTest, MissingInput) {
    EXPECT_THROW((void)graph::Cfg(input_.c_str()), std::runtime_error);
}

TEST_F(GraphTest, OutputError) {
    ASSERT_NO_FATAL_FAILURE(WriteInput("1 2"));
    graph::Cfg cfg(input_.c_str());
    EXPECT_THROW(cfg.DotDump(directory_.c_str()), std::runtime_error);
    EXPECT_THROW(cfg.DotDump(nullptr), std::runtime_error);
}

TEST_F(GraphTest, ProtectsIdenticalInputPath) {
    ASSERT_NO_FATAL_FAILURE(WriteInput("1 2\n"));
    graph::Cfg cfg(input_.c_str());
    graph::Dag idom = cfg.BuildIDomTree();
    graph::Dag postdom = cfg.BuildPostDomTree();
    EXPECT_THROW(cfg.DotDump(input_.c_str()), std::runtime_error);
    EXPECT_THROW(idom.DotDump(input_.c_str()), std::runtime_error);
    EXPECT_THROW(postdom.DotDump(input_.c_str()), std::runtime_error);
    std::ifstream input(input_);
    std::string line;
    ASSERT_TRUE(static_cast<bool>(std::getline(input, line)));
    EXPECT_EQ(line, "1 2");
}

} // namespace
