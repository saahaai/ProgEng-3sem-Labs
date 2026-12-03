#ifndef LAB3_DFS_H
#define LAB3_DFS_H

#include "TraversalDetail.h"

namespace graph_algorithms {

template<typename T, typename E>
NodeOrder<T, E> DFS(const Graph<T, E>& graph, const WeakPtr<const Node<T, E>>& start) {
    const detail::NodeIndex<T, E> nodes(graph);
    const int first = nodes.IndexOf(start);
    const auto direction = graph.IsDirected() ? detail::Direction::Outgoing : detail::Direction::Both;
    DynamicArray<bool> visited(nodes.Size(), false);
    DynamicArray<int> stack;

    NodeOrder<T, E> order;
    detail::DepthFirst(nodes, first, direction, visited, stack,
    [&](int vertex) {
        order.Append(nodes.NodeAt(vertex));
            }, [](int) {});
    return order;
}

} // namespace graph_algorithms

#endif
