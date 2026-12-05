#ifndef LAB3_GRAPH_H
#define LAB3_GRAPH_H

#include "Node.h"
#include "../seq/MutableArraySequence.h"
#include "../seq/MutableListSequence.h"
#include "../smrt_ptrs/UnqPtr.h"
#include "../smrt_ptrs/ShrdPtr.h"
#include "../seq/Sequence.h"
#include <utility>
#include "../errors/exceptions.h"
#include <functional>
#include <limits>
#include <stdexcept>

template<typename T, typename E>
class Graph {
private:
    UnqPtr<Sequence<ShrdPtr<Node<T, E>>>> nodes_;
    bool directed_;

    bool useArray_;
    ShrdPtr<bool> traversing_;
    bool editing_ = false;

    class EditGuard {
    public:
        explicit EditGuard(bool& editing) : editing_(editing) {
            if (editing_) {
                throw InvalidArgumentException("Graph - повторное изменение графа");
            }
            editing_ = true;
        }

        ~EditGuard() { editing_ = false; }

        EditGuard(const EditGuard&) = delete;
        EditGuard& operator=(const EditGuard&) = delete;

    private:
        bool& editing_;
    };

    template<typename U>
    UnqPtr<Sequence<U>> CreateSequence() const;
    void CheckMutation() const;
    void RemoveEdgeImpl(const WeakPtr<const Edge<T, E>>& edge);

    ShrdPtr<Node<T, E>> FindNode(const WeakPtr<const Node<T, E>>& node) const;
    ShrdPtr<Edge<T, E>> FindEdge(const WeakPtr<const Edge<T, E>>& edge) const;


public:
    Graph(bool directed, bool useArray);

    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    Graph(Graph&&) = delete;
    Graph& operator=(Graph&&) = delete;

    WeakPtr<const Node<T, E>> AddNode(const T& data);

    int GetNodeCount() const;

    bool IsDirected() const;

    WeakPtr<const Node<T, E>> GetNode(int index) const;

    void ForEachNode(const std::function<void(const WeakPtr<const Node<T, E>>&)>& action) const;

    WeakPtr<const Edge<T, E>> AddEdge(const WeakPtr<const Node<T, E>>& from,const WeakPtr<const Node<T, E>>& to,const E& data);

    void RemoveEdge(const WeakPtr<const Edge<T, E>>& edge);

    void RemoveNode(const WeakPtr<const Node<T, E>>& node);

    void SetNodeData(const WeakPtr<const Node<T, E>>& node,const T& data);

    int GetEdgeCount() const;

    void SetEdgeData(const WeakPtr<const Edge<T, E>>& edge,const E& data);

    void ForEachEdge(const std::function<void(const WeakPtr<const Edge<T, E>>&)>& action) const;

};

template<typename T, typename E>
void Graph<T, E>::CheckMutation() const {
    if (*traversing_.Get()) {
        throw InvalidArgumentException("Graph - изменение структуры во время обхода");
    }
}

template<typename T, typename E>
template<typename U>
UnqPtr<Sequence<U>> Graph<T, E>::CreateSequence() const {
    if (useArray_) {
        return MakeUnq<MutableArraySequence<U>>();
    } else {
        return MakeUnq<MutableListSequence<U>>();
    }
}

template<typename T, typename E>
Graph<T, E>::Graph(bool directed, bool useArray) : directed_(directed), useArray_(useArray), traversing_(MakeShrd<bool>(false)) {
    nodes_ = CreateSequence<ShrdPtr<Node<T, E>>>();
}

template<typename T, typename E>
WeakPtr<const Node<T, E>> Graph<T, E>::AddNode(const T& data) {
    EditGuard guard(editing_);
    CheckMutation();

    auto in = CreateSequence<ShrdPtr<Edge<T, E>>>();
    auto out = CreateSequence<ShrdPtr<Edge<T, E>>>();

    auto newNode = MakeShrd<Node<T, E>>(
        data,
        std::move(in),
        std::move(out),
        traversing_
    );

    nodes_->Append(newNode);

    return WeakPtr<const Node<T, E>>(newNode);
}

template<typename T, typename E>
int Graph<T, E>::GetNodeCount() const {
    return nodes_->GetLength();
}

template<typename T, typename E>
bool Graph<T, E>::IsDirected() const {
    return directed_;
}

template<typename T, typename E>
WeakPtr<const Node<T, E>> Graph<T, E>::GetNode(int index) const {
    return WeakPtr<const Node<T, E>>(nodes_->Get(index));
}

template<typename T, typename E>
void Graph<T, E>::ForEachNode(const std::function<void(const WeakPtr<const Node<T, E>>&)>& action) const {
    bool& flag = *traversing_.Get();
    bool previous = std::exchange(flag, true);

    try {
        nodes_->ForEach([&action](const ShrdPtr<Node<T, E>>& node) {
            action(WeakPtr<const Node<T, E>>(node));
        });
    } catch (...) {
        flag = previous;
        throw;
    }

    flag = previous;
}

template<typename T, typename E>
ShrdPtr<Node<T, E>> Graph<T, E>::FindNode(const WeakPtr<const Node<T, E>>& node) const {
    auto target = node.Lock();
    if (!target) {
        return ShrdPtr<Node<T, E>>();
    }
    ShrdPtr<Node<T, E>> result;
    nodes_->ForEach([&target, &result](const ShrdPtr<Node<T, E>>& current) {
        if (current.Get() == target.Get()) {
            result = current;
        }
    });

    return result;
}

template<typename T, typename E>
WeakPtr<const Edge<T, E>> Graph<T, E>::AddEdge(const WeakPtr<const Node<T, E>>& from,const WeakPtr<const Node<T, E>>& to,const E& data) {
    EditGuard guard(editing_);
    CheckMutation();
    auto start = FindNode(from);
    auto end = FindNode(to);

    if (!start || !end) {
        throw InvalidArgumentException("AddEdge - некорректное ребро");
    }
    if (start.Get() == end.Get()) {
        throw InvalidArgumentException("AddEdge - петли запрещены");
    }

    auto edge = MakeShrd<Edge<T, E>>(data,WeakPtr<Node<T, E>>(start),WeakPtr<Node<T, E>>(end));

    start->AddOut(edge);
    try {
        end->AddIn(edge);
    } catch (...) {
        start->RemoveOut(start->GetOutDegree() - 1);
        throw;
    }

    return WeakPtr<const Edge<T, E>>(edge);
}

template<typename T, typename E>
void Graph<T, E>::RemoveEdge(const WeakPtr<const Edge<T, E>>& edge) {
    EditGuard guard(editing_);
    CheckMutation();
    RemoveEdgeImpl(edge);
}

template<typename T, typename E>
void Graph<T, E>::RemoveEdgeImpl(const WeakPtr<const Edge<T, E>>& edge) {
    auto edgeS = edge.Lock();
    if (!edgeS) {
        throw InvalidArgumentException("RemoveEdge - некорректное ребро");
    }
    auto start = edgeS->GetFrom();
    auto end = edgeS->GetTo();
    auto from = FindNode(start);
    auto to = FindNode(end);
    if (!from || !to) {
        throw InvalidArgumentException("RemoveEdge - вершины не принадлежат графу");
    }
    int outIndex = -1;
    int inIndex = -1;
    int i = 0;

    from->ForEachOut([&outIndex, &i, &edgeS](const WeakPtr<const Edge<T, E>>& current) {
        if (current.Lock().Get() == edgeS.Get()) {
            outIndex = i;
        }
        ++i;
    });

    i = 0;
    to->ForEachIn([&inIndex, &i, &edgeS](const WeakPtr<const Edge<T, E>>& current) {
        if (current.Lock().Get() == edgeS.Get()) {
            inIndex = i;
        }
        ++i;
    });

    if (inIndex == -1 || outIndex == -1) {
        throw InvalidArgumentException("RemoveEdge - неправильное ребро");
    }

    from->RemoveOut(outIndex);
    to->RemoveIn(inIndex);
}


// Basic exception guarantee: allocation failure may leave some incident edges
// removed, but the remaining graph stays consistent.
template<typename T, typename E>
void Graph<T, E>::RemoveNode(const WeakPtr<const Node<T, E>>& node) {
    EditGuard guard(editing_);
    CheckMutation();
    auto target = FindNode(node);
    if (!target) {
        throw InvalidArgumentException("RemoveNode - Ноды нет в графе");
    }

    int node_index = -1;
    int i = 0;
    nodes_->ForEach([&target, &node_index, &i](const ShrdPtr<Node<T, E>>& current) {
        if (current.Get() == target.Get()) {
            node_index = i;
        }
        ++i;
    });

    while (target->GetOutDegree() > 0) {
        RemoveEdgeImpl(target->GetOut(0));
    }

    while (target->GetInDegree() > 0) {
        RemoveEdgeImpl(target->GetIn(0));
    }

    nodes_->RemoveAt(node_index);
}

template<typename T, typename E>
void Graph<T, E>::SetNodeData(const WeakPtr<const Node<T, E>>& node, const T& data) {
    EditGuard guard(editing_);
    auto target = FindNode(node);
    if (!target) {
        throw InvalidArgumentException("SetNodeData - вершина не принадлежит графу");
    }
    target->SetData(data);
}

template<typename T, typename E>
int Graph<T, E>::GetEdgeCount() const {
    int count = 0;
    nodes_->ForEach([&count](const ShrdPtr<Node<T, E>>& current) {
        const int degree = current->GetOutDegree();
        if (degree > std::numeric_limits<int>::max() - count) {
            throw std::overflow_error("Graph::GetEdgeCount - переполнение счётчика рёбер");
        }
        count += degree;
    });
    return count;
}

template<typename T, typename E>
ShrdPtr<Edge<T, E>> Graph<T, E>::FindEdge(const WeakPtr<const Edge<T, E>>& edge) const {
    auto edgeS = edge.Lock();
    if (!edgeS) {
        return ShrdPtr<Edge<T, E>>();
    }
    auto start = edgeS->GetFrom();
    auto from = FindNode(start);
    if (!from) {
        return ShrdPtr<Edge<T, E>>();
    }
    return from->FindOutEdge(edge);
}

template<typename T, typename E>
void Graph<T, E>::SetEdgeData(const WeakPtr<const Edge<T, E>>& edge,const E& data) {
    EditGuard guard(editing_);
    auto edgeS = FindEdge(edge);
    if (!edgeS) {
        throw InvalidArgumentException("SetEdgeData - ребро не принадлежит графу");
    }
    edgeS->SetData(data);
}

template<typename T, typename E>
void Graph<T, E>::ForEachEdge(const std::function<void(const WeakPtr<const Edge<T, E>>&)>& action) const {
    nodes_->ForEach([&action](const ShrdPtr<Node<T, E>>& current) {
        current->ForEachOut(action);
    });
}

#endif
