#pragma once

#include "Benchmarks.h"
#include "../core/Graph.h"

#include <algorithm>
#include <cstdint>
#include <random>
#include <set>
#include <vector>

namespace lab3_benchmarks::detail {

using IntGraph = Graph<int, int>;
using NodeHandle = WeakPtr<const Node<int, int>>;
using EdgeHandle = WeakPtr<const Edge<int, int>>;

struct Arc {
    int from;
    int to;
    int weight;
};

inline Timing Summarize(std::vector<double> times, Sampling settings) {
    std::sort(times.begin(), times.end());
    const auto middle = times.size() / 2;
    const double median = times.size() % 2 ? times[middle] : (times[middle - 1] + times[middle]) / 2;
    return {median, times.front(), times.back(), settings.repeats, settings.warmups};
}

inline int MaxEdges(int vertices) {
    // Experiment settings bound vertex counts before calling this function.
    return vertices * (vertices - 1) / 2;
}

inline std::vector<Arc> SparseInput(int vertices, int edges, std::uint32_t seed) {
    std::mt19937 random(seed);
    std::vector<Arc> input;
    input.reserve(edges);
    std::set<std::pair<int, int>> chosen;
    const auto add = [&](int from, int to) {
        if (chosen.emplace(from, to).second) {
            input.push_back({from, to, 1 + static_cast<int>(random() % 99)});
        }
    };
    for (int i = 1; i < vertices; ++i) add(i - 1, i);
    // Small graphs near saturation are filled by enumerating pairs.
    if (edges > MaxEdges(vertices) / 2) {
        for (int from = 0; from < vertices && static_cast<int>(input.size()) < edges; ++from) {
            for (int to = from + 1; to < vertices && static_cast<int>(input.size()) < edges; ++to) {
                add(from, to);
            }
        }
    } else {
        while (static_cast<int>(input.size()) < edges) {
            int from = static_cast<int>(random() % vertices);
            int to = static_cast<int>(random() % vertices);
            if (from > to) std::swap(from, to);
            if (from != to) add(from, to);
        }
    }
    return input;
}

inline UnqPtr<IntGraph> Build(int vertices, const std::vector<Arc>& input, bool array) {
    auto graph = MakeUnq<IntGraph>(false, array);
    std::vector<NodeHandle> nodes;
    nodes.reserve(vertices);
    for (int i = 0; i < vertices; ++i) nodes.push_back(graph->AddNode(i));
    for (const auto& arc : input) graph->AddEdge(nodes[arc.from], nodes[arc.to], arc.weight);
    return graph;
}

} // namespace lab3_benchmarks::detail
