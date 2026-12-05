#ifndef LAB3_EDGE_H
#define LAB3_EDGE_H


#include "../smrt_ptrs/WeakPtr.h"


template<typename T, typename E>
class Node;

template<typename T, typename E>
class Edge {
private:
    E data_;
    WeakPtr<Node<T, E>> from_;
    WeakPtr<Node<T, E>> to_;
public:
    Edge(const E& data
        , const WeakPtr<Node<T, E>>& from
        , const WeakPtr<Node<T, E>>& to);

    const E& GetData() const;
    void SetData(const E& data);

    WeakPtr<const Node<T, E>> GetFrom() const;
    WeakPtr<const Node<T, E>> GetTo() const;

};
// Лучше сделать интерфейс ноды и ребра
template<typename T, typename E>
Edge<T, E>::Edge(
    const E& data,
    const WeakPtr<Node<T, E>>& from,
    const WeakPtr<Node<T, E>>& to
) : data_(data),
    from_(from),
    to_(to) {}

template<typename T, typename E>
const E& Edge<T, E>::GetData() const {
    return data_;
}

template<typename T, typename E>
void Edge<T, E>::SetData(const E& data) {
    data_ = data;
}

template<typename T, typename E>
WeakPtr<const Node<T, E>> Edge<T, E>::GetFrom() const {
    return from_;
}

template<typename T, typename E>
WeakPtr<const Node<T, E>> Edge<T, E>::GetTo() const {
    return to_;
}


#endif
