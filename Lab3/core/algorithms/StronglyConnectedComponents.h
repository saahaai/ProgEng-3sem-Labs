#ifndef LAB3_STRONGLY_CONNECTED_COMPONENTS_H
#define LAB3_STRONGLY_CONNECTED_COMPONENTS_H

#include "TraversalDetail.h"

namespace graph_algorithms {

template<typename T, typename E>
Components<T, E> StronglyConnectedComponents(const Graph<T, E>& graph) {
    const detail::NodeIndex<T, E> nodes(graph);
    const auto forward = graph.IsDirected() ? detail::Direction::Outgoing : detail::Direction::Both;
    const auto backward = graph.IsDirected() ? detail::Direction::Incoming : detail::Direction::Both;
    DynamicArray<bool> visited(nodes.Size(), false);
    DynamicArray<int> stack;
    DynamicArray<int> finishOrder;
    finishOrder.Reserve(nodes.Size());

    for (int vertex = 0; vertex < nodes.Size(); ++vertex) {
        if (!visited[vertex]) {
            detail::DepthFirst(nodes, vertex, forward, visited, stack, [](int) {},
                               [&](int member) { finishOrder.push_back(member); });
        }
    }
    for (int vertex = 0; vertex < nodes.Size(); ++vertex) {
        visited[vertex] = false;
    }

    // Второй обход идёт по входящим рёбрам в порядке убывания времени выхода.
    Components<T, E> components;
    for (int i = finishOrder.GetSize(); i > 0; --i) {
        const int vertex = finishOrder[i - 1];
        if (!visited[vertex]) {
            auto component = MakeShrd<NodeOrder<T, E>>();
            detail::DepthFirst(nodes, vertex, backward, visited, stack,
                               [&](int member) { component->Append(nodes.NodeAt(member)); }, [](int) {});
            components.Append(component);
        }
    }
    return components;
}

} // namespace graph_algorithms

#endif
