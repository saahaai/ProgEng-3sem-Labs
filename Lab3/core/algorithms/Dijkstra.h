#ifndef LAB3_DIJKSTRA_H
#define LAB3_DIJKSTRA_H

#include "../PriorityQueue.h"
#include "TraversalDetail.h"
#include "WeightDetail.h"

namespace graph_algorithms {

template<typename Weight>
struct DijkstraResult {
    DynamicArray<std::optional<Weight>> distances;
    DynamicArray<int> predecessors;
};

template<typename T, typename E, typename WeightOf>
auto Dijkstra(const Graph<T, E>& graph, const WeakPtr<const Node<T, E>>& start,
              WeightOf weightOf) {
    using Weight = detail::EdgeWeight<WeightOf, E>;
    const detail::NodeIndex<T, E> nodes(graph);
    const int first = nodes.IndexOf(start);
    const bool directed = graph.IsDirected();
    DijkstraResult<Weight> result{
        DynamicArray<std::optional<Weight>>(nodes.Size()),
        DynamicArray<int>(nodes.Size(), -1)
    };

    DynamicArray<bool> settled(nodes.Size());
    DynamicArray<bool> overflowed(nodes.Size());

    struct Entry {
        Weight distance;
        int vertex;
    };
    const auto nearer = [](const Entry& a, const Entry& b) {
        return a.distance < b.distance;
    };
    PriorityQueue<Entry, decltype(nearer)> queue(nearer);

    const auto readWeight = [&](const E& data) {
        const Weight weight = detail::ReadWeight(weightOf, data);
        if (weight < Weight{}) {
            throw InvalidArgumentException("Dijkstra - отрицательный вес ребра");
        }
        return weight;
    };

    result.distances[first] = Weight{};
    queue.Push({Weight{}, first});
    while (!queue.IsEmpty()) {
        const Entry current = queue.Top();
        queue.Pop();
        const int vertex = current.vertex;
        if (settled[vertex]) {
            continue;
        }
        settled[vertex] = true;

        const auto relax = [&](const auto& edge, int neighbor) {
            if (!directed && settled[neighbor]) {
                return;
            }
            const Weight weight = readWeight(edge->GetData());
            if (settled[neighbor]) {
                return;
            }
            const auto candidate = detail::AddWeights(current.distance, weight);
            auto& distance = result.distances[neighbor];
            if (!candidate) {
                overflowed[neighbor] = true;
            } else if (!distance || *candidate < *distance) {
                distance = candidate;
                result.predecessors[neighbor] = vertex;
                queue.Push({*candidate, neighbor});
            }
        };

        const auto node = nodes.NodeAt(vertex).Lock();
        node->ForEachOut([&](const auto& handle) {
            const auto edge = handle.Lock();
            relax(edge, nodes.IndexOf(edge->GetTo()));
        });
        if (!directed) {
            node->ForEachIn([&](const auto& handle) {
                const auto edge = handle.Lock();
                relax(edge, nodes.IndexOf(edge->GetFrom()));
            });
        }
    }

    for (int vertex = 0; vertex < nodes.Size(); ++vertex) {
        if (!settled[vertex]) {
            nodes.NodeAt(vertex).Lock()->ForEachOut([&](const auto& handle) {
                const auto edge = handle.Lock();
                if (directed || !settled[nodes.IndexOf(edge->GetTo())]) {
                    readWeight(edge->GetData());
                }
            });
        }
    }
    for (int vertex = 0; vertex < nodes.Size(); ++vertex) {
        if (overflowed[vertex] && !result.distances[vertex]) {
            throw OverflowException("Dijkstra - переполнение расстояния");
        }
    }
    return result;
}

} // namespace graph_algorithms

#endif
