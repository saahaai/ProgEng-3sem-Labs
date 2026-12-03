#ifndef LAB3_PRIM_H
#define LAB3_PRIM_H

#include "../PriorityQueue.h"
#include "TraversalDetail.h"
#include "WeightDetail.h"

namespace graph_algorithms {

template<typename T, typename E, typename Weight>
struct PrimResult {
    DynamicArray<WeakPtr<const Edge<T, E>>> edges;
    Weight totalWeight{};
};

template<typename T, typename E, typename WeightOf>
auto Prim(const Graph<T, E>& graph, WeightOf weightOf) {
    if (graph.IsDirected()) {
        throw InvalidArgumentException("Prim - требуется неориентированный граф");
    }
    using Weight = detail::EdgeWeight<WeightOf, E>;
    const detail::NodeIndex<T, E> nodes(graph);
    DynamicArray<bool> included(nodes.Size());
    PrimResult<T, E, Weight> result;

    struct Entry {
        Weight weight;
        int vertex;
        WeakPtr<const Edge<T, E>> edge;
    };
    const auto lighter = [](const Entry& a, const Entry& b) {
        return a.weight < b.weight;
    };
    PriorityQueue<Entry, decltype(lighter)> queue(lighter);

    const auto includeVertex = [&](int vertex) {
        included[vertex] = true;
        const auto node = nodes.NodeAt(vertex).Lock();
        const auto offer = [&](const auto& handle, bool outgoing) {
            const auto edge = handle.Lock();
            const int index = nodes.IndexOf(outgoing ? edge->GetTo() : edge->GetFrom());
            if (!included[index]) {
                const Weight weight = detail::ReadWeight(weightOf, edge->GetData());
                queue.Push({weight, index, handle});
            }
        };
        node->ForEachOut([&](const auto& edge) {
            offer(edge, true);
        });
        node->ForEachIn([&](const auto& edge) {
            offer(edge, false);
        });
    };

    for (int root = 0; root < nodes.Size(); ++root) {
        if (included[root]) {
            continue;
        }
        includeVertex(root);
        while (!queue.IsEmpty()) {
            const Entry current = queue.Top();
            queue.Pop();
            if (included[current.vertex]) {
                continue;
            }
            // Check every partial sum, even when the final mathematical sum would fit.
            const auto total = detail::AddWeights(result.totalWeight, current.weight);
            if (!total) {
                throw OverflowException("Prim - переполнение суммарного веса");
            }
            result.totalWeight = *total;
            result.edges.push_back(current.edge);
            includeVertex(current.vertex);
        }
    }
    return result;
}

} // namespace graph_algorithms

#endif
