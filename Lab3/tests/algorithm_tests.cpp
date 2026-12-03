#include "../core/algorithms/BFS.h"
#include "../core/algorithms/DFS.h"
#include "../core/algorithms/TopologicalSort.h"
#include "../core/algorithms/ConnectedComponents.h"
#include "../core/algorithms/StronglyConnectedComponents.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using namespace graph_algorithms;

struct Label {
    int id;
    explicit Label(int value) : id(value) {}
};

using TestGraph = Graph<Label, std::string>;
using Handle = WeakPtr<const Node<Label, std::string>>;
using Order = NodeOrder<Label, std::string>;

#define CHECK(condition) do { if (!(condition)) throw std::runtime_error( \
    "line " + std::to_string(__LINE__) + ": " #condition); } while (false)

template<typename Action>
void ExpectInvalid(const Action& action) {
    try {
        action();
    } catch (const InvalidArgumentException&) {
        return;
    }
    throw std::runtime_error("expected InvalidArgumentException");
}

std::vector<int> Values(const Order& order) {
    std::vector<int> result;
    order.ForEach([&](const Handle& node) { result.push_back(node.Lock()->GetData().id); });
    return result;
}

std::vector<std::vector<int>> Groups(const Components<Label, std::string>& components) {
    std::vector<std::vector<int>> result;
    components.ForEach([&](const auto& component) {
        auto group = Values(*component);
        std::sort(group.begin(), group.end());
        result.push_back(std::move(group));
    });
    std::sort(result.begin(), result.end());
    return result;
}

template<typename Traverse>
void TestTraversal(bool directed, bool array, bool breadthFirst, const Traverse& traverse) {
    TestGraph graph(directed, array);
    TestGraph other(directed, array);
    const auto foreign = other.AddNode(Label(0));
    ExpectInvalid([&] { traverse(graph, Handle{}); });
    ExpectInvalid([&] { traverse(graph, foreign); });
    const auto a = graph.AddNode(Label(0));
    const auto b = graph.AddNode(Label(1));
    const auto c = graph.AddNode(Label(2));
    const auto d = graph.AddNode(Label(3));
    const auto e = graph.AddNode(Label(4));
    const auto isolated = graph.AddNode(Label(5));

    graph.AddEdge(a, b, "ab");
    graph.AddEdge(a, b, "parallel");
    graph.AddEdge(a, c, "ac");
    graph.AddEdge(b, d, "bd");
    graph.AddEdge(d, c, "dc");
    graph.AddEdge(c, b, "cb");
    graph.AddEdge(e, a, "ea");

    auto order = traverse(graph, a);
    auto expected = breadthFirst ? std::vector<int>{0, 1, 2} : std::vector<int>{0, 1, 3, 2};
    if (breadthFirst) {
        if (!directed) expected.push_back(4);
        expected.push_back(3);
    } else if (!directed) {
        expected.push_back(4);
    }
    CHECK(Values(order) == expected);
    CHECK(Values(traverse(graph, isolated)) == std::vector<int>{5});

    const auto removed = graph.AddNode(Label(0));
    const auto held = removed.Lock();
    graph.RemoveNode(removed);
    CHECK(!removed.Expired());
    ExpectInvalid([&] { traverse(graph, removed); });
    auto expired = graph.AddNode(Label(0));
    graph.RemoveNode(expired);
    CHECK(expired.Expired());
    ExpectInvalid([&] { traverse(graph, expired); });

    CHECK(graph.GetNodeCount() == 6 && graph.GetEdgeCount() == 7);
    CHECK(a.Lock()->GetInDegree() == 1 && a.Lock()->GetOutDegree() == 3);
    graph.RemoveNode(a);
    CHECK(order.Get(0).Expired());
}

void TestTopological(bool directed, bool array) {
    TestGraph graph(directed, array);
    if (directed) {
        CHECK(TopologicalSort(graph).GetLength() == 0);
    } else {
        ExpectInvalid([&] { TopologicalSort(graph); });
    }
    const auto a = graph.AddNode(Label(0));
    const auto b = graph.AddNode(Label(1));
    const auto c = graph.AddNode(Label(2));
    const auto d = graph.AddNode(Label(3));
    const auto e = graph.AddNode(Label(4));
    graph.AddEdge(c, a, "ca");
    graph.AddEdge(c, a, "parallel");
    graph.AddEdge(b, a, "ba");
    graph.AddEdge(e, d, "ed");

    if (!directed) {
        ExpectInvalid([&] { TopologicalSort(graph); });
        return;
    }
    auto sorted = TopologicalSort(graph);
    auto values = Values(sorted);
    CHECK(values.size() == 5);
    auto position = [&](int id) { return std::find(values.begin(), values.end(), id); };
    CHECK(position(0) != values.end() && position(3) != values.end());
    CHECK(position(2) < position(0) && position(1) < position(0));
    CHECK(position(4) < position(3));
    const auto cycle = graph.AddEdge(a, c, "ac");
    ExpectInvalid([&] { TopologicalSort(graph); });
    CHECK(graph.GetEdgeCount() == 5 && a.Lock()->GetInDegree() == 3);
    graph.RemoveEdge(cycle);
    CHECK(Values(TopologicalSort(graph)) == values);
}

void TestComponents(bool directed, bool array, bool strong) {
    TestGraph graph(directed, array);
    const auto find = strong ? StronglyConnectedComponents<Label, std::string>
                             : ConnectedComponents<Label, std::string>;
    CHECK(find(graph).GetLength() == 0);
    const auto a = graph.AddNode(Label(0));
    const auto b = graph.AddNode(Label(1));
    const auto c = graph.AddNode(Label(2));
    const auto d = graph.AddNode(Label(3));
    const auto e = graph.AddNode(Label(4));
    graph.AddNode(Label(5));
    const auto f = graph.AddNode(Label(6));
    const auto g = graph.AddNode(Label(7));
    graph.AddNode(Label(5));
    graph.AddEdge(b, a, "ba");
    graph.AddEdge(b, a, "parallel");
    graph.AddEdge(a, b, "ab");
    graph.AddEdge(c, b, "cb");
    graph.AddEdge(c, d, "cd");
    graph.AddEdge(d, e, "de");
    graph.AddEdge(e, c, "ec");
    graph.AddEdge(g, f, "gf");

    const auto expected = strong && directed
        ? std::vector<std::vector<int>>{{0, 1}, {2, 3, 4}, {5}, {5}, {6}, {7}}
        : std::vector<std::vector<int>>{{0, 1, 2, 3, 4}, {5}, {5}, {6, 7}};
    CHECK(Groups(find(graph)) == expected);
    CHECK(graph.GetNodeCount() == 9 && graph.GetEdgeCount() == 8);
    CHECK(a.Lock()->GetInDegree() == 2 && a.Lock()->GetOutDegree() == 1);
}

} // namespace

int main(int argc, char** argv) {
    if (argc != 4) return 2;
    const std::string storage = argv[1], mode = argv[2], algorithm = argv[3];
    const bool array = storage == "array";
    const bool directed = mode == "directed";
    try {
        if (algorithm == "bfs") {
            TestTraversal(directed, array, true, BFS<Label, std::string>);
        } else if (algorithm == "dfs") {
            TestTraversal(directed, array, false, DFS<Label, std::string>);
        } else if (algorithm == "topological") {
            TestTopological(directed, array);
        } else if (algorithm == "connected") {
            TestComponents(directed, array, false);
        } else if (algorithm == "strongly_connected") {
            TestComponents(directed, array, true);
        } else {
            return 2;
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
