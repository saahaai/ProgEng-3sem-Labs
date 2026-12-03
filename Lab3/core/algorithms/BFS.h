#ifndef LAB3_BFS_H
#define LAB3_BFS_H

#include "TraversalDetail.h"

namespace graph_algorithms {

template<typename T, typename E>
NodeOrder<T, E> BFS(const Graph<T, E>& graph, const WeakPtr<const Node<T, E>>& start) {
    const detail::NodeIndex<T, E> nodes(graph);
    const int first = nodes.IndexOf(start);
    const auto direction = graph.IsDirected() ? detail::Direction::Outgoing : detail::Direction::Both;
    DynamicArray<bool> visited(nodes.Size(), false);
    DynamicArray<int> queue(nodes.Size());
    int tail = 0;

    NodeOrder<T, E> order;
    visited[first] = true;
    queue[tail++] = first;
    for (int head = 0; head < tail; ++head) {
        const int vertex = queue[head];
        order.Append(nodes.NodeAt(vertex));
        nodes.ForEachNeighbor(vertex, direction, [&](int neighbor) {
            if (!visited[neighbor]) {
                visited[neighbor] = true;
                queue[tail++] = neighbor;
            }
        });
    }
    return order;
}

}

#endif
