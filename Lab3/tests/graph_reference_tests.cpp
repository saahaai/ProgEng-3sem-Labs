#include "../core/algorithms/BFS.h"
#include "../core/algorithms/DFS.h"
#include "../core/algorithms/ConnectedComponents.h"
#include "../core/algorithms/StronglyConnectedComponents.h"
#include "../core/algorithms/Dijkstra.h"
#include "../core/algorithms/Prim.h"
#include "../core/algorithms/Coloring.h"
#include "../core/algorithms/GraphGenerator.h"
#include "../core/algorithms/TopologicalSort.h"

#include <algorithm>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

namespace {

using namespace graph_algorithms;
using IntGraph = Graph<int, int>;
using Arc = std::tuple<int, int, int>;
constexpr int Infinity = std::numeric_limits<int>::max();
const auto Weight = [](int value) { return value; };

#define CHECK(condition) do { if (!(condition)) throw std::runtime_error( +    "line " + std::to_string(__LINE__) + ": " #condition); } while (false)

std::vector<int> Values(const NodeOrder<int, int>& order) {
    std::vector<int> result;
    order.ForEach([&](const auto& node) { result.push_back(node.Lock()->GetData()); });
    return result;
}

auto Snapshot(const IntGraph& graph) {
    std::vector<int> vertices;
    std::vector<Arc> edges;
    graph.ForEachNode([&](const auto& node) { vertices.push_back(node.Lock()->GetData()); });
    graph.ForEachEdge([&](const auto& handle) {
        const auto edge = handle.Lock();
        edges.emplace_back(edge->GetFrom().Lock()->GetData(), edge->GetTo().Lock()->GetData(),
                           edge->GetData());
    });
    return std::make_tuple(graph.IsDirected(), vertices, edges);
}

std::vector<Arc> BothDirections(const std::vector<Arc>& edges) {
    auto result = edges;
    for (const auto& [from, to, weight] : edges) result.emplace_back(to, from, weight);
    return result;
}

std::vector<int> BellmanFord(int size, const std::vector<Arc>& edges, int start, bool unitWeights) {
    std::vector<int> distances(size, Infinity);
    distances[start] = 0;
    for (int pass = 1; pass < size; ++pass) {
        for (const auto& [from, to, weight] : edges) {
            if (distances[from] != Infinity) {
                distances[to] = std::min(distances[to], distances[from] + (unitWeights ? 1 : weight));
            }
        }
    }
    return distances;
}

std::vector<int> ComponentIds(const Components<int, int>& groups, int size) {
    std::vector<int> ids(size, -1);
    int component = 0;
    groups.ForEach([&](const auto& group) {
        CHECK(group->GetLength() > 0);
        for (int vertex : Values(*group)) {
            CHECK(vertex >= 0 && vertex < size && ids[vertex] == -1);
            ids[vertex] = component;
        }
        ++component;
    });
    CHECK(std::find(ids.begin(), ids.end(), -1) == ids.end());
    return ids;
}

void CheckTraversals(const IntGraph& graph, const std::vector<Arc>& arcs,
                     const std::vector<Arc>& undirected) {
    const int size = graph.GetNodeCount();
    const auto weak = ComponentIds(ConnectedComponents(graph), size);
    const auto strong = ComponentIds(StronglyConnectedComponents(graph), size);
    std::vector<std::vector<int>> hops;
    for (int start = 0; start < size; ++start) hops.push_back(BellmanFord(size, arcs, start, true));
    for (int start = 0; start < size; ++start) {
        const auto weakHops = BellmanFord(size, undirected, start, true);
        for (int to = 0; to < size; ++to) {
            CHECK((weak[start] == weak[to]) == (weakHops[to] != Infinity));
            CHECK((strong[start] == strong[to]) ==
                  (hops[start][to] != Infinity && hops[to][start] != Infinity));
        }
        const auto bfs = Values(BFS(graph, graph.GetNode(start)));
        const auto dfs = Values(DFS(graph, graph.GetNode(start)));
        std::set<int> reachable;
        for (int to = 0; to < size; ++to) if (hops[start][to] != Infinity) reachable.insert(to);
        CHECK(bfs.size() == reachable.size() && dfs.size() == reachable.size());
        CHECK(std::set<int>(bfs.begin(), bfs.end()) == reachable);
        CHECK(std::set<int>(dfs.begin(), dfs.end()) == reachable);
        CHECK(bfs.front() == start && dfs.front() == start);
        CHECK(std::is_sorted(bfs.begin(), bfs.end(), [&](int a, int b) {
            return hops[start][a] < hops[start][b];
        }));
    }
}

void CheckDijkstra(const IntGraph& graph, const std::vector<Arc>& arcs) {
    const int size = graph.GetNodeCount();
    for (int start = 0; start < size; ++start) {
        const auto expected = BellmanFord(size, arcs, start, false);
        const auto actual = Dijkstra(graph, graph.GetNode(start), Weight);
        CHECK(actual.distances.GetSize() == size && actual.predecessors.GetSize() == size);
        for (int to = 0; to < size; ++to) {
            if (expected[to] == Infinity) {
                CHECK(!actual.distances.Get(to) && actual.predecessors.Get(to) == -1);
                continue;
            }
            CHECK(actual.distances.Get(to) == expected[to]);
            int current = to;
            for (int steps = 0; current != start; ++steps) {
                CHECK(steps < size);
                const int previous = actual.predecessors.Get(current);
                CHECK(previous >= 0 && previous < size && actual.distances.Get(previous));
                CHECK(std::any_of(arcs.begin(), arcs.end(), [&](const Arc& arc) {
                    const auto [from, dest, weight] = arc;
                    return from == previous && dest == current &&
                           *actual.distances.Get(previous) + weight == *actual.distances.Get(current);
                }));
                current = previous;
            }
            CHECK(actual.predecessors.Get(start) == -1);
        }
    }
}

// Kruskal only needs component labels here. The test graphs are small.
std::vector<int> SeparateComponents(int size) {
    std::vector<int> labels(size);
    std::iota(labels.begin(), labels.end(), 0);
    return labels;
}

bool Merge(std::vector<int>& labels, int from, int to) {
    const int old = labels[to], replacement = labels[from];
    if (old == replacement) return false;
    std::replace(labels.begin(), labels.end(), old, replacement);
    return true;
}

void CheckPrim(IntGraph& graph, std::vector<Arc> edges) {
    // Reweight the same graph to exercise signed and equal weights in the forest.
    std::vector<WeakPtr<const Edge<int, int>>> handles;
    graph.ForEachEdge([&](const auto& edge) { handles.push_back(edge); });
    for (const auto& handle : handles) graph.SetEdgeData(handle, handle.Lock()->GetData() - 4);
    for (auto& arc : edges) std::get<2>(arc) -= 4;
    const auto before = Snapshot(graph);
    const auto result = Prim(graph, Weight);
    const int size = graph.GetNodeCount();
    auto forest = SeparateComponents(size);
    int observedWeight = 0;
    for (int i = 0; i < result.edges.GetSize(); ++i) {
        const auto edge = result.edges.GetRef(i).Lock();
        CHECK(edge && std::any_of(handles.begin(), handles.end(), [&](const auto& handle) {
            return handle.Lock().Get() == edge.Get();
        }));
        const int from = edge->GetFrom().Lock()->GetData();
        const int to = edge->GetTo().Lock()->GetData();
        CHECK(Merge(forest, from, to));
        observedWeight += edge->GetData();
    }
    auto reference = SeparateComponents(size);
    int expectedWeight = 0;
    std::sort(edges.begin(), edges.end(), [](const Arc& a, const Arc& b) {
        return std::get<2>(a) < std::get<2>(b);
    });
    for (const auto& [from, to, weight] : edges) {
        if (Merge(reference, from, to)) expectedWeight += weight;
        CHECK(forest[from] == forest[to]);
    }
    CHECK(result.totalWeight == observedWeight && observedWeight == expectedWeight);
    CHECK(Snapshot(graph) == before);
}

void CheckColorings(const IntGraph& graph, const std::vector<Arc>& edges) {
    const int size = graph.GetNodeCount();
    std::vector<int> degree(size);
    for (const auto& edge : edges) {
        ++degree[std::get<0>(edge)];
        ++degree[std::get<1>(edge)];
    }

    std::vector<int> order(size);
    std::iota(order.begin(), order.end(), 0);
    for (bool welsh : {false, true}) {
        if (welsh) {
            std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
                return degree[a] > degree[b];
            });
        }
        std::vector<int> expected(size, -1);
        for (int vertex : order) {
            // Scan the original edge list and collect the colors used by its neighbors.
            std::set<int> blocked;
            for (const auto& edge : edges) {
                const int from = std::get<0>(edge), to = std::get<1>(edge);
                if (from == vertex) blocked.insert(expected[to]);
                if (to == vertex) blocked.insert(expected[from]);
            }
            int color = 0;
            while (blocked.count(color)) ++color;
            expected[vertex] = color;
        }
        const auto actual = welsh ? WelshPowell(graph) : GreedyColoring(graph);
        CHECK(actual.colors.GetSize() == size);
        CHECK(actual.colorCount == 1 + *std::max_element(expected.begin(), expected.end()));
        for (int i = 0; i < size; ++i) CHECK(actual.colors.Get(i) == expected[i]);
    }
}

void RandomGraphs(bool directed, bool array) {
    constexpr unsigned seed = 8731;
    std::mt19937 random(seed);
    for (int sample = 0; sample < 50; ++sample) {
        try {
            const int size = 2 + static_cast<int>(random() % 8);
            IntGraph graph(directed, array);
            for (int i = 0; i < size; ++i) graph.AddNode(i);
            std::vector<Arc> edges;
            const int count = static_cast<int>(random() % (size * size));
            for (int i = 0; i < count; ++i) {
                const int from = static_cast<int>(random() % size), to = static_cast<int>(random() % size);
                if (from != to) {
                    const int weight = static_cast<int>(random() % 9);
                    edges.emplace_back(from, to, weight);
                    graph.AddEdge(graph.GetNode(from), graph.GetNode(to), weight);
                }
            }
            const auto before = Snapshot(graph);
            const auto undirected = BothDirections(edges);
            const auto& arcs = directed ? edges : undirected;
            CheckTraversals(graph, arcs, undirected);
            CheckDijkstra(graph, arcs);
            CheckColorings(graph, edges);
            CHECK(Snapshot(graph) == before);
            if (!directed) CheckPrim(graph, edges);
        } catch (const std::exception& error) {
            throw std::runtime_error("seed " + std::to_string(seed) + ", sample " +
                                     std::to_string(sample) + ": " + error.what());
        }
    }
}

void CheckTopological(const IntGraph& graph) {
    const auto order = Values(TopologicalSort(graph));
    const int size = graph.GetNodeCount();
    CHECK(static_cast<int>(order.size()) == size);
    std::vector<int> position(size, -1);
    for (int i = 0; i < size; ++i) {
        CHECK(order[i] >= 0 && order[i] < size && position[order[i]] == -1);
        position[order[i]] = i;
    }
    const auto snapshot = Snapshot(graph);
    for (const auto& [from, to, weight] : std::get<2>(snapshot)) {
        (void)weight;
        CHECK(position[from] < position[to]);
    }
}

void Integration() {
    const auto vertex = [](int index) { return index; };
    const auto weight = [](int, int) { return 7; };
    GraphGenerationOptions options{GraphTopology::RandomDag, 36, true, true, 0.15, 924};
    const auto array = GenerateGraph(options, vertex, weight);
    options.useArray = false;
    const auto list = GenerateGraph(options, vertex, weight);
    CHECK(Snapshot(*array) == Snapshot(*list));
    for (auto* graph : {array.Get(), list.Get()}) {
        const auto before = Snapshot(*graph);
        CheckTopological(*graph);
        const auto start = graph->GetNode(0);
        const auto end = graph->GetNode(options.nodeCount - 1);
        const auto oldBfs = Values(BFS(*graph, start));
        const auto oldDistance = Dijkstra(*graph, start, Weight).distances.Get(options.nodeCount - 1);
        CHECK(!oldDistance || *oldDistance >= 7);
        CHECK(Snapshot(*graph) == before);
        const auto shortcut = graph->AddEdge(start, end, 0);
        const auto edited = Snapshot(*graph);
        CHECK(Dijkstra(*graph, start, Weight).distances.Get(options.nodeCount - 1) == 0);
        const auto newBfs = Values(BFS(*graph, start));
        CHECK(std::find(newBfs.begin(), newBfs.end(), options.nodeCount - 1) != newBfs.end());
        CheckTopological(*graph);
        CHECK(Snapshot(*graph) == edited);
        graph->RemoveEdge(shortcut);
        CHECK(Values(BFS(*graph, start)) == oldBfs);
        CHECK(Dijkstra(*graph, start, Weight).distances.Get(options.nodeCount - 1) == oldDistance);
        CHECK(Snapshot(*graph) == before);
    }
    CHECK(Values(BFS(*array, array->GetNode(0))) == Values(BFS(*list, list->GetNode(0))));

    for (bool useArray : {true, false}) {
        const GraphGenerationOptions chain{GraphTopology::Chain, 5000, true, useArray};
        const auto longGraph = GenerateGraph(chain, vertex, weight);
        const auto before = Snapshot(*longGraph);
        const auto start = longGraph->GetNode(0);
        const auto bfs = Values(BFS(*longGraph, start));
        const auto dfs = Values(DFS(*longGraph, start));
        CHECK(bfs.size() == 5000 && dfs == bfs);
        for (int i = 0; i < 5000; ++i) CHECK(dfs[i] == i);
        CHECK(Dijkstra(*longGraph, start, Weight).distances.Get(4999) == 4999 * 7);
        CHECK(ConnectedComponents(*longGraph).GetLength() == 1);
        CHECK(StronglyConnectedComponents(*longGraph).GetLength() == 5000);
        CHECK(Snapshot(*longGraph) == before);
        for (int i = 0; i < 32; ++i) {
            auto temporary = GenerateGraph({GraphTopology::Tree, 24, true, useArray, 0.5,
                                            static_cast<unsigned>(i)}, vertex, weight);
            const auto held = temporary->GetNode(0);
            CHECK(BFS(*temporary, held).GetLength() == 24);
            temporary.Reset();
            CHECK(held.Expired());
        }
    }
}

} // namespace

int main(int argc, char** argv) {
    try {
        if (argc == 2 && std::string(argv[1]) == "integration") {
            Integration();
        } else if (argc == 3) {
            RandomGraphs(std::string(argv[2]) == "directed", std::string(argv[1]) == "array");
        } else {
            return 2;
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
