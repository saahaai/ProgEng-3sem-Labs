#ifndef LAB3_TRAVERSAL_DETAIL_H
#define LAB3_TRAVERSAL_DETAIL_H

#include "../Graph.h"

namespace graph_algorithms {

template<typename T, typename E>
using NodeOrder = MutableArraySequence<WeakPtr<const Node<T, E>>>;

template<typename T, typename E>
using Components = MutableArraySequence<ShrdPtr<const NodeOrder<T, E>>>;

namespace detail {

enum class Direction { Outgoing, Incoming, Both };

template<typename T, typename E>
class NodeIndex {
    using NodeType = Node<T, E>;

    struct Entry {
        const NodeType* node = nullptr;
        int index = 0;
    };

    std::size_t capacity_;
    UnqPtr<Entry[]> entries_;
    UnqPtr<WeakPtr<const NodeType>[]> nodes_;
    int size_;

public:
    explicit NodeIndex(const Graph<T, E>& graph)
        : capacity_(2 * static_cast<std::size_t>(graph.GetNodeCount()) + 1),
          entries_(MakeUnqArray<Entry>(capacity_)),
          nodes_(MakeUnqArray<WeakPtr<const NodeType>>(graph.GetNodeCount())),
          size_(graph.GetNodeCount()) {
        int index = 0;
        graph.ForEachNode([&](const auto& node) {
            const auto locked = node.Lock();
            entries_[FindSlot(locked.Get())] = {locked.Get(), index};
            nodes_[index++] = node;
        });
    }

    int Size() const { return size_; }

    const WeakPtr<const NodeType>& NodeAt(int index) const { return nodes_[index]; }

    int IndexOf(const WeakPtr<const NodeType>& node) const {
        const auto locked = node.Lock();
        if (locked) {
            const auto& entry = entries_[FindSlot(locked.Get())];
            if (entry.node) {
                return entry.index;
            }
        }
        throw InvalidArgumentException("Вершина не принадлежит графу");
    }

    template<typename Action>
    void ForEachNeighbor(int index, Direction direction, const Action& action) const {
        const auto node = nodes_[index].Lock();
        if (direction != Direction::Incoming) {
            node->ForEachOut([&](const auto& edge) {
                action(IndexOf(edge.Lock()->GetTo()));
            });
        }
        if (direction != Direction::Outgoing) {
            node->ForEachIn([&](const auto& edge) {
                action(IndexOf(edge.Lock()->GetFrom()));
            });
        }
    }

private:
    std::size_t FindSlot(const NodeType* node) const {
        // При коллизии проверяем следующие ячейки. Как минимум половина таблицы свободна.
        std::size_t slot = std::hash<const NodeType*>{}(node) % capacity_;
        while (entries_[slot].node && entries_[slot].node != node) {
            slot = (slot + 1) % capacity_;
        }
        return slot;
    }
};

template<typename T, typename E, typename OnEnter, typename OnExit>
void DepthFirst(const NodeIndex<T, E>& nodes, int start, Direction direction,
                DynamicArray<bool>& visited, DynamicArray<int>& stack,
                const OnEnter& onEnter, const OnExit& onExit) {
    stack.push_back(start);
    while (stack.GetSize() > 0) {
        const int vertex = stack.Get(stack.GetSize() - 1);
        stack.pop_back();

        // Отрицательное число отмечает возврат из вершины после её потомков.
        if (vertex < 0) {
            onExit(-(vertex + 1));
            continue;
        }
        if (visited[vertex]) {
            continue;
        }

        visited[vertex] = true;
        onEnter(vertex);
        stack.push_back(-vertex - 1);
        int first = stack.GetSize();
        nodes.ForEachNeighbor(vertex, direction, [&](int neighbor) {
            if (!visited[neighbor]) {
                stack.push_back(neighbor);
            }
        });
        // Вершина, добавленная первой при обходе рёбер, должна быть снята первой.
        for (int last = stack.GetSize() - 1; first < last; ++first, --last) {
            std::swap(stack[first], stack[last]);
        }
    }
}

} // namespace detail
} // namespace graph_algorithms

#endif
