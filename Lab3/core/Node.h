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

public:
    Node(
    const T& data,
    UnqPtr<Sequence<ShrdPtr<Edge<T, E>>>> in,
    UnqPtr<Sequence<ShrdPtr<Edge<T, E>>>> out);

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

};

template<typename T, typename E>
Node<T, E>::Node(const T& data,
    UnqPtr<Sequence<ShrdPtr<Edge<T, E>>>> in,
    UnqPtr<Sequence<ShrdPtr<Edge<T, E>>>> out)
        : data_(data)
        , in_(std::move(in))
        , out_(std::move(out)) {
            if (!in_ || !out_) {
                throw NullPointerException(
                    "Node::Node: in or out должны быть не nullptr"
                );
            }
            if (in_->GetLength() != 0 || out_->GetLength() != 0) {
                throw InvalidArgumentException(
                    "Node::Node: последовательности должны быть пустыми"
                );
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
    in_->Append(edge);
}

template<typename T, typename E>
void Node<T, E>::AddOut(const ShrdPtr<Edge<T, E>>& edge) {
    out_->Append(edge);
}

template<typename T, typename E>
void Node<T, E>::RemoveIn(int index) {
    in_->RemoveAt(index);
}

template<typename T, typename E>
void Node<T, E>::RemoveOut(int index) {
    out_->RemoveAt(index);
}

template<typename T, typename E>
void Node<T, E>::ForEachIn(const std::function<void(const WeakPtr<const Edge<T, E>>&)>& action) const {
    in_->ForEach([&action](const ShrdPtr<Edge<T, E>>& edge) {
        action(WeakPtr<const Edge<T, E>>(edge));
    });
}

template<typename T, typename E>
void Node<T, E>::ForEachOut(const std::function<void(const WeakPtr<const Edge<T, E>>&)>& action) const {
    out_->ForEach([&action](const ShrdPtr<Edge<T, E>>& edge) {
        action(WeakPtr<const Edge<T, E>>(edge));
    });
}



#endif
