ц#ifndef LAB3_CONNECTED_COMPONENTS_H
#define LAB3_CONNECTED_COMPONENTS_H

#include "TraversalDetail.h"

namespace graph_algorithms {

template<typename T, typename E>
Components<T, E> ConnectedComponents(const Graph<T, E>& graph) {
    const detail::NodeIndex<T, E> nodes(graph);
    DynamicArray<bool> visited(nodes.Size(), false);
    DynamicArray<int> stack;
    Components<T, E> components;

    for (int vertex = 0; vertex < nodes.Size(); ++vertex) {
        if (!visited[vertex]) {
            auto component = MakeShrd<NodeOrder<T, E>>();
            detail::DepthFirst(nodes, vertex, detail::Direction::Both, visited, stack,
                               [&](int member) { component->Append(nodes.NodeAt(member)); }, [](int) {});
            components.Append(component);
        }
    }
    return components;
}

} // namespace graph_algorithms

#endif
