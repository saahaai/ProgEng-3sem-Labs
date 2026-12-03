#include "../core/algorithms/BFS.h"
#include "../core/algorithms/DFS.h"
#include "../core/algorithms/TopologicalSort.h"
#include "../core/algorithms/ConnectedComponents.h"
#include "../core/algorithms/StronglyConnectedComponents.h"
#include "../core/algorithms/Dijkstra.h"
#include "../core/algorithms/Prim.h"
#include "../core/algorithms/Coloring.h"
#include "../core/algorithms/GraphGenerator.h"

#include <algorithm>
#include <iostream>
#include <limits>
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
    const auto checkOrder = [&] {
        const auto values = Values(TopologicalSort(graph));
        auto sorted = values;
        std::sort(sorted.begin(), sorted.end());
        CHECK((sorted == std::vector<int>{0, 1, 2, 3, 4}));
        graph.ForEachEdge([&](const auto& handle) {
            const auto edge = handle.Lock();
            const int from = edge->GetFrom().Lock()->GetData().id;
            const int to = edge->GetTo().Lock()->GetData().id;
            CHECK(std::find(values.begin(), values.end(), from) <
                  std::find(values.begin(), values.end(), to));
        });
    };
    checkOrder();
    const auto cycle = graph.AddEdge(a, c, "ac");
    ExpectInvalid([&] { TopologicalSort(graph); });
    CHECK(graph.GetEdgeCount() == 5 && a.Lock()->GetInDegree() == 3);
    graph.RemoveEdge(cycle);
    checkOrder();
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

template<typename Action>
void ExpectOverflow(const Action& action) {
    try {
        action();
    } catch (const OverflowException&) {
        return;
    }
    throw std::runtime_error("expected OverflowException");
}

struct Cost {
    long long value;
};

void TestDijkstra(bool directed, bool array) {
    Graph<int, Cost> graph(directed, array);
    using Start = WeakPtr<const Node<int, Cost>>;
    const auto weight = &Cost::value;
    ExpectInvalid([&] { Dijkstra(graph, Start{}, weight); });
    const auto a = graph.AddNode(0);
    const auto single = Dijkstra(graph, a, weight);
    CHECK(single.distances.GetSize() == 1 && single.distances.Get(0) == 0);
    CHECK(single.predecessors.Get(0) == -1);

    Graph<int, Cost> other(directed, array);
    const auto foreign = other.AddNode(0);
    ExpectInvalid([&] { Dijkstra(graph, foreign, weight); });
    const auto removed = graph.AddNode(-1);
    const auto held = removed.Lock();
    graph.RemoveNode(removed);
    ExpectInvalid([&] { Dijkstra(graph, removed, weight); });
    const auto expired = graph.AddNode(-1);
    graph.RemoveNode(expired);
    CHECK(expired.Expired());
    ExpectInvalid([&] { Dijkstra(graph, expired, weight); });

    const auto b = graph.AddNode(1);
    const auto c = graph.AddNode(2);
    const auto d = graph.AddNode(3);
    const auto e = graph.AddNode(4);
    const auto isolated = graph.AddNode(5);
    graph.AddEdge(a, b, {9});
    const auto parallel = graph.AddEdge(a, b, {4});
    graph.AddEdge(a, c, {1});
    graph.AddEdge(c, b, {1});
    graph.AddEdge(b, d, {0});
    graph.AddEdge(e, a, {3});

    int calls = 0;
    const auto result = Dijkstra(graph, a, [&](const Cost& cost) {
        ++calls;
        return cost.value;
    });
    CHECK(calls == 6 && result.distances.GetSize() == 6);
    CHECK(result.distances.Get(0) == 0 && result.predecessors.Get(0) == -1);
    CHECK(result.distances.Get(1) == 2 && result.predecessors.Get(1) == 2);
    CHECK(result.distances.Get(2) == 1 && result.predecessors.Get(2) == 0);
    CHECK(result.distances.Get(3) == 2 && result.predecessors.Get(3) == 1);
    if (directed) {
        CHECK(!result.distances.Get(4) && result.predecessors.Get(4) == -1);
    } else {
        CHECK(result.distances.Get(4) == 3 && result.predecessors.Get(4) == 0);
    }
    CHECK(!result.distances.Get(5) && result.predecessors.Get(5) == -1);
    CHECK(graph.GetNodeCount() == 6 && graph.GetEdgeCount() == 6);
    CHECK(parallel.Lock()->GetData().value == 4);

    const auto disconnected = graph.AddNode(6);
    const auto negative = graph.AddEdge(isolated, disconnected, {-1});
    ExpectInvalid([&] { Dijkstra(graph, a, weight); });
    graph.RemoveEdge(negative);
    graph.SetEdgeData(parallel, {-1});
    ExpectInvalid([&] { Dijkstra(graph, a, weight); });

    Graph<int, unsigned long long> large(directed, array);
    const auto x = large.AddNode(0);
    const auto y = large.AddNode(1);
    const auto z = large.AddNode(2);
    const auto max = std::numeric_limits<unsigned long long>::max();
    const auto unsignedWeight = [](unsigned long long value) { return value; };
    large.AddEdge(x, y, 1);
    if (directed) {
        large.AddEdge(y, z, max);
    } else {
        large.AddEdge(z, y, max);
    }
    int overflowCalls = 0;
    ExpectOverflow([&] {
        Dijkstra(large, x, [&](unsigned long long value) {
            ++overflowCalls;
            return value;
        });
    });
    CHECK(overflowCalls == 2);
    large.AddEdge(x, z, max);
    const auto finite = Dijkstra(large, x, unsignedWeight);
    CHECK(finite.distances.Get(2) == max && finite.predecessors.Get(2) == 0);

    Graph<int, double> floating(directed, array);
    const auto f = floating.AddNode(0);
    const auto g = floating.AddNode(1);
    const auto h = floating.AddNode(2);
    const auto floatingWeight = [](double value) { return value; };
    const auto fg = floating.AddEdge(f, g, 0.25);
    const auto gh = floating.AddEdge(g, h, 0.5);
    CHECK(Dijkstra(floating, f, floatingWeight).distances.Get(2) == 0.75);
    floating.SetEdgeData(fg, std::numeric_limits<double>::quiet_NaN());
    ExpectInvalid([&] { Dijkstra(floating, f, floatingWeight); });
    floating.SetEdgeData(fg, std::numeric_limits<double>::infinity());
    ExpectInvalid([&] { Dijkstra(floating, f, floatingWeight); });
    floating.SetEdgeData(fg, std::numeric_limits<double>::max());
    floating.SetEdgeData(gh, std::numeric_limits<double>::max());
    ExpectOverflow([&] { Dijkstra(floating, f, floatingWeight); });
}

void TestPrim(bool directed, bool array) {
    Graph<int, Cost> graph(directed, array);
    const auto weight = &Cost::value;
    if (directed) {
        ExpectInvalid([&] { Prim(graph, weight); });
        const auto a = graph.AddNode(0);
        const auto b = graph.AddNode(1);
        graph.AddEdge(a, b, {1});
        ExpectInvalid([&] { Prim(graph, weight); });
        return;
    }
    const auto empty = Prim(graph, weight);
    CHECK(empty.edges.GetSize() == 0 && empty.totalWeight == 0);
    graph.AddNode(-1);
    const auto isolated = Prim(graph, weight);
    CHECK(isolated.edges.GetSize() == 0 && isolated.totalWeight == 0);
    const auto a = graph.AddNode(0);
    const auto b = graph.AddNode(1);
    const auto c = graph.AddNode(2);
    graph.AddEdge(b, a, {8});
    const auto ab = graph.AddEdge(b, a, {-2});
    graph.AddEdge(a, c, {5});
    const auto bc = graph.AddEdge(c, b, {2});
    const auto d = graph.AddNode(3);
    const auto e = graph.AddNode(4);
    const auto de = graph.AddEdge(e, d, {4});
    int calls = 0;
    const auto forest = Prim(graph, [&](const Cost& cost) {
        ++calls;
        return cost.value;
    });
    CHECK(calls == 5 && forest.edges.GetSize() == 3 && forest.totalWeight == 4);
    for (const auto& expected : {ab, bc, de}) {
        bool found = false;
        for (int i = 0; i < forest.edges.GetSize(); ++i) {
            found = found || forest.edges.GetRef(i).Lock().Get() == expected.Lock().Get();
        }
        CHECK(found);
    }
    CHECK(graph.GetNodeCount() == 6 && graph.GetEdgeCount() == 5);

    Graph<int, Cost> large(false, array);
    const auto x = large.AddNode(0);
    const auto y = large.AddNode(1);
    const auto z = large.AddNode(2);
    const auto first = large.AddEdge(x, y, {std::numeric_limits<long long>::max()});
    const auto second = large.AddEdge(y, z, {1});
    ExpectOverflow([&] { Prim(large, weight); });
    const auto end = large.AddNode(3);
    const auto cancel = large.AddEdge(z, end, {-1});
    // Current limitation: the final weight would fit, but the prefix max + 1 does not.
    ExpectOverflow([&] { Prim(large, weight); });
    large.RemoveEdge(cancel);
    large.SetEdgeData(first, {std::numeric_limits<long long>::lowest()});
    large.SetEdgeData(second, {-1});
    ExpectOverflow([&] { Prim(large, weight); });

    Graph<int, double> floating(false, array);
    const auto f = floating.AddNode(0);
    const auto g = floating.AddNode(1);
    const auto h = floating.AddNode(2);
    const auto floatingWeight = [](double value) { return value; };
    const auto fg = floating.AddEdge(f, g, -0.25);
    const auto gh = floating.AddEdge(g, h, 0.5);
    CHECK(Prim(floating, floatingWeight).totalWeight == 0.25);
    floating.SetEdgeData(fg, std::numeric_limits<double>::max());
    floating.SetEdgeData(gh, std::numeric_limits<double>::max());
    ExpectOverflow([&] { Prim(floating, floatingWeight); });
    floating.SetEdgeData(fg, std::numeric_limits<double>::infinity());
    ExpectInvalid([&] { Prim(floating, floatingWeight); });
}

void TestColoring(bool directed, bool array) {
    TestGraph graph(directed, array);
    for (const auto color : {GreedyColoring<Label, std::string>, WelshPowell<Label, std::string>}) {
        const auto empty = color(graph);
        CHECK(empty.colors.GetSize() == 0 && empty.colorCount == 0);
    }
    const auto a = graph.AddNode(Label(0));
    const auto d = graph.AddNode(Label(1));
    const auto b = graph.AddNode(Label(2));
    const auto c = graph.AddNode(Label(3));
    const auto isolated = graph.AddNode(Label(4));
    CHECK(GreedyColoring(graph).colorCount == 1 && WelshPowell(graph).colorCount == 1);
    graph.AddEdge(b, a, "ab");
    graph.AddEdge(b, c, "bc");
    graph.AddEdge(b, c, "parallel");
    graph.AddEdge(d, c, "cd");

    const auto check = [&](const ColoringResult& result, int expectedCount) {
        CHECK(result.colors.GetSize() == graph.GetNodeCount() && result.colorCount == expectedCount);
        for (int i = 0; i < result.colors.GetSize(); ++i) {
            CHECK(result.colors.Get(i) >= 0 && result.colors.Get(i) < expectedCount);
        }
        graph.ForEachEdge([&](const auto& weak) {
            const auto edge = weak.Lock();
            const int from = edge->GetFrom().Lock()->GetData().id;
            const int to = edge->GetTo().Lock()->GetData().id;
            CHECK(result.colors.Get(from) != result.colors.Get(to));
        });
        CHECK(result.colors.Get(isolated.Lock()->GetData().id) == 0);
    };
    const auto greedy = GreedyColoring(graph);
    check(greedy, 3);
    CHECK(greedy.colors.Get(0) == 0 && greedy.colors.Get(1) == 0);
    CHECK(greedy.colors.Get(2) == 1 && greedy.colors.Get(3) == 2);
    const auto welsh = WelshPowell(graph);
    check(welsh, 2);
    CHECK(welsh.colors.Get(2) == 0 && welsh.colors.Get(3) == 1);
    CHECK(graph.GetNodeCount() == 5 && graph.GetEdgeCount() == 4);

    const auto label = [](int index) { return Label(index); };
    const auto edge = [](int, int) { return std::string{}; };
    for (auto topology : {GraphTopology::Complete, GraphTopology::Cycle, GraphTopology::Star}) {
        for (int size : {5, 6}) {
            const auto generated = GenerateGraph({topology, size, directed, array}, label, edge);
            const int expected = topology == GraphTopology::Complete ? size :
                                 topology == GraphTopology::Cycle && size == 5 ? 3 : 2;
            for (const auto color : {GreedyColoring<Label, std::string>, WelshPowell<Label, std::string>}) {
                const auto result = color(*generated);
                CHECK(result.colors.GetSize() == size && result.colorCount == expected);
                std::vector<bool> used(result.colorCount);
                for (int i = 0; i < size; ++i) {
                    const int value = result.colors.Get(i);
                    CHECK(value >= 0 && value < result.colorCount);
                    used[value] = true;
                }
                CHECK(std::all_of(used.begin(), used.end(), [](bool value) { return value; }));
                generated->ForEachEdge([&](const auto& handle) {
                    const auto current = handle.Lock();
                    const int from = current->GetFrom().Lock()->GetData().id;
                    const int to = current->GetTo().Lock()->GetData().id;
                    CHECK(result.colors.Get(from) != result.colors.Get(to));
                });
            }
        }
    }
}

void TestGeneration(bool directed, bool array) {
    using Topology = GraphTopology;
    const auto label = [](int index) { return Label(index); };
    const auto edgeData = [](int from, int to) {
        return std::to_string(from) + ":" + std::to_string(to);
    };
    const auto generate = [&](Topology topology, int size, double density = 0.5,
                              unsigned seed = 451) {
        return GenerateGraph({topology, size, directed, array, density, seed}, label, edgeData);
    };
    const auto edges = [&](const TestGraph& graph) {
        CHECK(graph.IsDirected() == directed);
        const int size = graph.GetNodeCount();
        for (int i = 0; i < size; ++i) {
            CHECK(graph.GetNode(i).Lock()->GetData().id == i);
        }
        std::vector<int> pairs;
        graph.ForEachEdge([&](const auto& weak) {
            const auto edge = weak.Lock();
            int from = edge->GetFrom().Lock()->GetData().id;
            int to = edge->GetTo().Lock()->GetData().id;
            CHECK(from != to && edge->GetData() == edgeData(from, to));
            if (!directed && from > to) {
                std::swap(from, to);
            }
            pairs.push_back(from * size + to);
        });
        std::sort(pairs.begin(), pairs.end());
        CHECK(std::adjacent_find(pairs.begin(), pairs.end()) == pairs.end());
        CHECK(static_cast<int>(pairs.size()) == graph.GetEdgeCount());
        return pairs;
    };
    const auto chain = generate(Topology::Chain, 4);
    CHECK((edges(*chain) == std::vector<int>{1, 6, 11}));
    const auto star = generate(Topology::Star, 4);
    CHECK((edges(*star) == std::vector<int>{1, 2, 3}));
    const auto cycle = generate(Topology::Cycle, 4);
    const auto cycleEdges = directed ? std::vector<int>{1, 6, 11, 12} : std::vector<int>{1, 3, 6, 11};
    CHECK(edges(*cycle) == cycleEdges);
    if (directed) {
        CHECK((edges(*generate(Topology::Cycle, 2)) == std::vector<int>{1, 2}));
    } else {
        ExpectInvalid([&] { generate(Topology::Cycle, 2); });
        CHECK((edges(*generate(Topology::Cycle, 3)) == std::vector<int>{1, 2, 5}));
    }
    ExpectInvalid([&] { generate(Topology::Cycle, 1); });
    ExpectInvalid([&] { generate(Topology::Cycle, 0); });

    const auto complete = edges(*generate(Topology::Complete, 5));
    CHECK(complete.size() == (directed ? 20u : 10u));
    CHECK(edges(*generate(Topology::Random, 5, 1.0)) == complete);
    CHECK(edges(*generate(Topology::Random, 5, 0.0)).empty());
    const auto random = edges(*generate(Topology::Random, 10));
    CHECK(!random.empty() && random.size() < (directed ? 90u : 45u));
    CHECK(edges(*generate(Topology::Random, 10)) == random);

    const auto tree = generate(Topology::Tree, 10);
    CHECK(edges(*tree).size() == 9);
    CHECK(edges(*tree) == edges(*generate(Topology::Tree, 10)));
    CHECK(BFS(*tree, tree->GetNode(0)).GetLength() == 10);
    CHECK(tree->GetNode(0).Lock()->GetInDegree() == 0);
    for (int i = 1; i < 10; ++i) {
        const auto node = tree->GetNode(i).Lock();
        CHECK(node->GetInDegree() == 1);
        CHECK(node->GetIn(0).Lock()->GetFrom().Lock()->GetData().id < i);
    }

    if (directed) {
        const auto dag = generate(Topology::RandomDag, 10);
        const auto dagEdges = edges(*dag);
        CHECK(!dagEdges.empty() && dagEdges.size() < 45);
        CHECK(edges(*generate(Topology::RandomDag, 10)) == dagEdges);
        for (int edge : dagEdges) {
            CHECK(edge / 10 < edge % 10);
        }
        CHECK(TopologicalSort(*dag).GetLength() == 10);
        CHECK(edges(*generate(Topology::RandomDag, 5, 1.0)).size() == 10);
        CHECK(edges(*generate(Topology::RandomDag, 5, 0.0)).empty());
        for (int size : {0, 1}) {
            const auto small = generate(Topology::RandomDag, size, 1.0);
            CHECK(small->GetNodeCount() == size && edges(*small).empty());
            CHECK(TopologicalSort(*small).GetLength() == size);
        }
    } else {
        ExpectInvalid([&] { generate(Topology::RandomDag, 5); });
    }
    for (auto topology : {Topology::Chain, Topology::Star, Topology::Complete,
                          Topology::Tree, Topology::Random}) {
        const auto empty = generate(topology, 0);
        const auto single = generate(topology, 1);
        CHECK(empty->GetNodeCount() == 0 && edges(*empty).empty());
        CHECK(single->GetNodeCount() == 1 && edges(*single).empty());
    }
    ExpectInvalid([&] { generate(Topology::Chain, -1); });
    ExpectInvalid([&] { generate(static_cast<Topology>(-1), 4); });
    ExpectInvalid([&] { generate(Topology::Random, 4, -0.1); });
    ExpectInvalid([&] { generate(Topology::Random, 4, 1.1); });
    ExpectInvalid([&] { generate(Topology::Random, 4, std::numeric_limits<double>::quiet_NaN()); });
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
        } else if (algorithm == "dijkstra") {
            TestDijkstra(directed, array);
        } else if (algorithm == "prim") {
            TestPrim(directed, array);
        } else if (algorithm == "coloring") {
            TestColoring(directed, array);
        } else if (algorithm == "generation") {
            TestGeneration(directed, array);
        } else {
            return 2;
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
