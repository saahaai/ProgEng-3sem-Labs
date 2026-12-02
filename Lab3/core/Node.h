#ifndef LAB3_NODE_H
#define LAB3_NODE_H

#include "Edge.h"
#include "../smrt_ptrs/UnqPtr.h"
#include "../smrt_ptrs/ShrdPtr.h"
#include "../seq/Sequence.h"
#include <utility>
#include "../errors/exceptions.h"
#include <functional>



template<typename T, typename E>
class Node {
private:
    T data_;
    UnqPtr<Sequence<ShrdPtr<Edge<T, E>>>> in_;
    UnqPtr<Sequence<ShrdPtr<Edge<T, E>>>> out_;
    ShrdPtr<bool> traversing_;

    void CheckMutation() const {
        if (*traversing_.Get()) {
            throw InvalidArgumentException("Node - изменение структуры во время обхода");
        }
    }

public:
    Node(
    const T& data,
    UnqPtr<Sequence<ShrdPtr<Edge<T, E>>>> in,
    UnqPtr<Sequence<ShrdPtr<Edge<T, E>>>> out,
    const ShrdPtr<bool>& traversing);

    Node(const Node&) = delete;
    Node& operator=(const Node&) = delete;

    Node(Node&&) = delete;
    Node& operator=(Node&&) = delete;

    const T& GetData() const;
    void SetData(const T& data);

    int GetInDegree() const;
    int GetOutDegree() const;

    WeakPtr<const Edge<T, E>> GetIn(int index) const;
    WeakPtr<const Edge<T, E>> GetOut(int index) const;

    void AddIn(const ShrdPtr<Edge<T, E>>& edge);
    void AddOut(const ShrdPtr<Edge<T, E>>& edge);

    void RemoveIn(int index);
    void RemoveOut(int index);

    void ForEachIn(const std::function<void(const WeakPtr<const Edge<T, E>>&)>& action) const;

    void ForEachOut(const std::function<void(const WeakPtr<const Edge<T, E>>&)>& action) const;

    ShrdPtr<Edge<T, E>> FindOutEdge(const WeakPtr<const Edge<T, E>>& edge);

};

template<typename T, typename E>
Node<T, E>::Node(
    const T& data,
    UnqPtr<Sequence<ShrdPtr<Edge<T, E>>>> in,
    UnqPtr<Sequence<ShrdPtr<Edge<T, E>>>> out,
    const ShrdPtr<bool>& traversing
)
    : data_(data),
      in_(std::move(in)),
      out_(std::move(out)),
      traversing_(traversing) {

    if (!in_ || !out_ || !traversing_) {
        throw NullPointerException("Node::Node - некорректные указатели");
    }

    if (in_->GetLength() != 0 || out_->GetLength() != 0) {
        throw InvalidArgumentException("Node::Node - последовательности должны быть пустыми");
    }
}

template<typename T, typename E>
const T& Node<T, E>::GetData() const {
    return data_;
}

template<typename T, typename E>
void Node<T, E>::SetData(const T& data) {
    data_ = data;
}

template<typename T, typename E>
int Node<T, E>::GetInDegree() const {
    return in_->GetLength();
}

template<typename T, typename E>
int Node<T, E>::GetOutDegree() const {
    return out_->GetLength();
}


template<typename T, typename E>
WeakPtr<const Edge<T, E>> Node<T, E>::GetIn(int index) const {
    return WeakPtr<const Edge<T, E>>(in_->Get(index));
}

template<typename T, typename E>
WeakPtr<const Edge<T, E>> Node<T, E>::GetOut(int index) const {
    return WeakPtr<const Edge<T, E>>(out_->Get(index));
}

template<typename T, typename E>
void Node<T, E>::AddIn(const ShrdPtr<Edge<T, E>>& edge) {
    CheckMutation();
    in_->Append(edge);
}

template<typename T, typename E>
void Node<T, E>::AddOut(const ShrdPtr<Edge<T, E>>& edge) {
    CheckMutation();
    out_->Append(edge);
}

template<typename T, typename E>
void Node<T, E>::RemoveIn(int index) {
    CheckMutation();
    in_->RemoveAt(index);
}

template<typename T, typename E>
void Node<T, E>::RemoveOut(int index) {
    CheckMutation();
    out_->RemoveAt(index);
}

template<typename T, typename E>
void Node<T, E>::ForEachIn(const std::function<void(const WeakPtr<const Edge<T, E>>&)>& action) const {
    bool& flag = *traversing_.Get();
    bool previous = std::exchange(flag, true);

    try {
        in_->ForEach([&action](const ShrdPtr<Edge<T, E>>& edge) {
            action(WeakPtr<const Edge<T, E>>(edge));
        });
    } catch (...) {
        flag = previous;
        throw;
    }

    flag = previous;
}

template<typename T, typename E>
void Node<T, E>::ForEachOut(const std::function<void(const WeakPtr<const Edge<T, E>>&)>& action) const {
    bool& flag = *traversing_.Get();
    bool previous = std::exchange(flag, true);

    try {
        out_->ForEach([&action](const ShrdPtr<Edge<T, E>>& edge) {
            action(WeakPtr<const Edge<T, E>>(edge));
        });
    } catch (...) {
        flag = previous;
        throw;
    }

    flag = previous;
}


template<typename T, typename E>
ShrdPtr<Edge<T, E>> Node<T, E>::FindOutEdge(const WeakPtr<const Edge<T, E>>& edge) {
    auto target = edge.Lock();
    if (!target) {
        return ShrdPtr<Edge<T, E>>();
    }
    ShrdPtr<Edge<T, E>> result;
    out_->ForEach([&target, &result](const ShrdPtr<Edge<T, E>>& current) {
        if (current.Get() == target.Get()) {
            result = current;
        }
    });
    return result;
}



#endif
