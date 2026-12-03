#ifndef LAB3_GRAPH_GENERATOR_H
#define LAB3_GRAPH_GENERATOR_H

#include "../Graph.h"

#include <cstdint>
#include <random>
#include <type_traits>

namespace graph_algorithms {

enum class GraphTopology { Chain, Cycle, Star, Complete, Tree, Random, RandomDag };

struct GraphGenerationOptions {
    GraphTopology topology = GraphTopology::Chain;
    int nodeCount = 0;
    bool directed = false;
    bool useArray = true;
    double density = 0.5;
    std::uint32_t seed = 0;
};

template<typename MakeNode, typename MakeEdge>
auto GenerateGraph(const GraphGenerationOptions& options, MakeNode makeNode, MakeEdge makeEdge) {
    using T = std::decay_t<decltype(makeNode(0))>;
    using E = std::decay_t<decltype(makeEdge(0, 0))>;
    const int size = options.nodeCount;
    const auto topology = options.topology;
    if (size < 0 || topology < GraphTopology::Chain || topology > GraphTopology::RandomDag ||
        !(options.density >= 0.0 && options.density <= 1.0)) {
        throw InvalidArgumentException("GenerateGraph - некорректные параметры");
    }
    if (topology == GraphTopology::RandomDag && !options.directed) {
        throw InvalidArgumentException("GenerateGraph - DAG должен быть ориентированным");
    }
    if (topology == GraphTopology::Cycle && size < (options.directed ? 2 : 3)) {
        throw InvalidArgumentException("GenerateGraph - слишком мало вершин для цикла");
    }

    auto graph = MakeUnq<Graph<T, E>>(options.directed, options.useArray);
    DynamicArray<WeakPtr<const Node<T, E>>> nodes(size);
    for (int i = 0; i < size; ++i) {
        nodes[i] = graph->AddNode(makeNode(i));
    }
    const auto addEdge = [&](int from, int to) {
        graph->AddEdge(nodes[from], nodes[to], makeEdge(from, to));
    };
    std::mt19937 engine(options.seed);

    switch (topology) {
        case GraphTopology::Chain:
        case GraphTopology::Cycle:
            for (int i = 1; i < size; ++i) {
                addEdge(i - 1, i);
            }
            if (topology == GraphTopology::Cycle) {
                addEdge(size - 1, 0);
            }
            break;
        case GraphTopology::Star:
            for (int i = 1; i < size; ++i) {
                addEdge(0, i);
            }
            break;
        case GraphTopology::Tree:
            // Each new vertex attaches to one earlier vertex.
            for (int i = 1; i < size; ++i) {
                std::uniform_int_distribution<int> parent(0, i - 1);
                addEdge(parent(engine), i);
            }
            break;
        case GraphTopology::Complete:
        case GraphTopology::Random:
        case GraphTopology::RandomDag: {
            if (topology != GraphTopology::Complete && options.density == 0.0) {
                break;
            }
            std::bernoulli_distribution includeEdge(options.density);
            // Undirected graphs and DAGs consider each unordered pair once.
            const bool orderedPairs = options.directed && topology != GraphTopology::RandomDag;
            for (int from = 0; from < size; ++from) {
                for (int to = orderedPairs ? 0 : from + 1; to < size; ++to) {
                    if (from != to && (topology == GraphTopology::Complete || includeEdge(engine))) {
                        addEdge(from, to);
                    }
                }
            }
            break;
        }
    }
    return graph;
}

} // namespace graph_algorithms

#endif
