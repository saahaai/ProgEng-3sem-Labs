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

template<typename T, typename E>
class Graph {
private:
    UnqPtr<Sequence<ShrdPtr<Node<T, E>>>> nodes_;
    bool directed_;
    bool useArray_;

public:
    Graph(bool directed, bool useArray);
    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    Graph(Graph&&) = delete;
    Graph& operator=(Graph&&) = delete;

};

template<typename T, typename E>
Graph<T, E>::Graph(bool directed, bool useArray) : directed_(directed), useArray_(useArray) {
    if (useArray_) {
        nodes_ = MakeUnq<MutableArraySequence<ShrdPtr<Node<T, E>>>>();
    } else {
        nodes_ = MakeUnq<MutableListSequence<ShrdPtr<Node<T, E>>>>();
    }
}


#endif
