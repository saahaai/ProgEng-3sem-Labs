#ifndef LAB3_PRIORITYQUEUE_H
#define LAB3_PRIORITYQUEUE_H

#include "../errors/exceptions.h"
#include "../seq/DynamicArray.h"

#include <functional>
#include <utility>

// Comparisons and element moves/swaps used to restore heap order must not throw.
// If they throw, the heap invariant is not guaranteed.
template <typename T, typename Compare = std::less<T>>
class PriorityQueue {
public:
    explicit PriorityQueue(Compare compare = Compare{});
    void Push(T value);
    void Pop();
    const T& Top() const;
    bool IsEmpty() const;
    int GetSize() const;

private:
    DynamicArray<T> elements_;
    Compare compare_;

    void SiftUp(int index);
    void SiftDown(int index);
};

template <typename T, typename Compare>
PriorityQueue<T, Compare>::PriorityQueue(Compare compare)
    : compare_(std::move(compare)) {}

template <typename T, typename Compare>
void PriorityQueue<T, Compare>::Push(T value) {
    elements_.push_back(std::move(value));
    SiftUp(GetSize() - 1);
}

template <typename T, typename Compare>
void PriorityQueue<T, Compare>::Pop() {
    if (IsEmpty()) {
        throw EmptyContainerException("PriorityQueue::Pop - очередь пуста");
    }

    if (GetSize() == 1) {
        elements_.pop_back();
        return;
    }

    std::swap(elements_[0], elements_[GetSize() - 1]);
    elements_.pop_back();
    SiftDown(0);
}

template <typename T, typename Compare>
const T& PriorityQueue<T, Compare>::Top() const {
    if (IsEmpty()) {
        throw EmptyContainerException("PriorityQueue::Top - очередь пуста");
    }
    return elements_.GetRef(0);
}

template <typename T, typename Compare>
bool PriorityQueue<T, Compare>::IsEmpty() const {
    return GetSize() == 0;
}

template <typename T, typename Compare>
int PriorityQueue<T, Compare>::GetSize() const {
    return elements_.GetSize();
}

template <typename T, typename Compare>
void PriorityQueue<T, Compare>::SiftUp(int index) {
    while (index > 0) {
        const int parent = (index - 1) / 2;
        if (!compare_(elements_[index], elements_[parent])) {
            break;
        }
        std::swap(elements_[index], elements_[parent]);
        index = parent;
    }
}

template <typename T, typename Compare>
void PriorityQueue<T, Compare>::SiftDown(int index) {
    const int size = GetSize();
    while (index < size / 2) {
        int child = 2 * index + 1;
        const int right = child + 1;
        if (right < size && compare_(elements_[right], elements_[child])) {
            child = right;
        }
        if (!compare_(elements_[child], elements_[index])) {
            break;
        }
        std::swap(elements_[child], elements_[index]);
        index = child;
    }
}

#endif
