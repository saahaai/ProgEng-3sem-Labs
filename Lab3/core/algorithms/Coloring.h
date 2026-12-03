#ifndef LAB3_COLORING_H
#define LAB3_COLORING_H

#include "TraversalDetail.h"

#include <algorithm>

namespace graph_algorithms {

struct ColoringResult {
    DynamicArray<int> colors; // Zero-based colors, indexed by Graph::GetNode.
    int colorCount = 0;
};

namespace detail {

template<typename T, typename E>
ColoringResult ColorInOrder(const NodeIndex<T, E>& nodes, const DynamicArray<int>& order) {
    ColoringResult result{DynamicArray<int>(nodes.Size(), -1), 0};
    DynamicArray<int> blockedBy(nodes.Size(), -1);
    for (int i = 0; i < order.GetSize(); ++i) {
        const int vertex = order.GetRef(i);
        nodes.ForEachNeighbor(vertex, Direction::Both, [&](int neighbor) {
            const int color = result.colors[neighbor];
            if (color >= 0) {
                blockedBy[color] = vertex;
            }
        });

        // Mark colors with the current vertex index to avoid clearing the array.
        int color = 0;
        while (blockedBy[color] == vertex) {
            ++color;
        }
        result.colors[vertex] = color;
        if (color == result.colorCount) {
            ++result.colorCount;
        }
    }
    return result;
}

} // namespace detail

template<typename T, typename E>
ColoringResult GreedyColoring(const Graph<T, E>& graph) {
    const detail::NodeIndex<T, E> nodes(graph);
    DynamicArray<int> order(nodes.Size());
    for (int i = 0; i < nodes.Size(); ++i) {
        order[i] = i;
    }
    return detail::ColorInOrder(nodes, order);
}

template<typename T, typename E>
ColoringResult WelshPowell(const Graph<T, E>& graph) {
    const detail::NodeIndex<T, E> nodes(graph);
    DynamicArray<int> order(nodes.Size());
    DynamicArray<long long> degrees(nodes.Size());
    for (int i = 0; i < nodes.Size(); ++i) {
        const auto node = nodes.NodeAt(i).Lock();
        degrees[i] = static_cast<long long>(node->GetInDegree()) + node->GetOutDegree();
        order[i] = i;
    }
    if (nodes.Size() > 1) {
        int* first = &order[0];
        std::sort(first, first + nodes.Size(), [&](int a, int b) {
            if (degrees[a] == degrees[b]) {
                return a < b;
            }
            return degrees[a] > degrees[b];
        });
    }
    return detail::ColorInOrder(nodes, order);
}

} // namespace graph_algorithms

#endif
