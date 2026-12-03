#ifndef LAB3_TOPOLOGICAL_SORT_H
#define LAB3_TOPOLOGICAL_SORT_H

#include "TraversalDetail.h"

namespace graph_algorithms {

template<typename T, typename E>
NodeOrder<T, E> TopologicalSort(const Graph<T, E>& graph) {
    if (!graph.IsDirected()) {
        throw InvalidArgumentException("Топологическая сортировка требует ориентированного графа");
    }

    const detail::NodeIndex<T, E> nodes(graph);
    DynamicArray<int> inDegree(nodes.Size());
    DynamicArray<int> queue(nodes.Size());
    int tail = 0;

    for (int vertex = 0; vertex < nodes.Size(); ++vertex) {
        inDegree[vertex] = nodes.NodeAt(vertex).Lock()->GetInDegree();
        if (inDegree[vertex] == 0) {
            queue[tail++] = vertex;
        }
    }

    NodeOrder<T, E> order;
    for (int head = 0; head < tail; ++head) {
        const int vertex = queue[head];
        order.Append(nodes.NodeAt(vertex));
        // Каждое кратное ребро отдельно уменьшает входящую степень.
        nodes.ForEachNeighbor(vertex, detail::Direction::Outgoing, [&](int neighbor) {
            if (--inDegree[neighbor] == 0) {
                queue[tail++] = neighbor;
            }
        });
    }
    if (tail != nodes.Size()) {
        throw InvalidArgumentException("Топологическая сортировка невозможна: граф содержит цикл");
    }
    return order;
}

} // namespace graph_algorithms

#endif
