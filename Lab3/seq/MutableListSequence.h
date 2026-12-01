#ifndef LABARATORNAYA2_MUTABLELISTSEQUENCE_H
#define LABARATORNAYA2_MUTABLELISTSEQUENCE_H

#include "ListSequence.h"

template <typename T>
class MutableListSequence : public ListSequence<T> {
public:
    MutableListSequence();
    MutableListSequence(const T* items, int size);
    explicit MutableListSequence(const LinkedList<T>& list);
    MutableListSequence(const MutableListSequence<T>& other);
    MutableListSequence<T>& operator=(const MutableListSequence<T>& other);
    MutableListSequence(MutableListSequence<T>&& other) = default;
    MutableListSequence<T>& operator=(MutableListSequence<T>&& other) = default;
    ~MutableListSequence() override = default;

    Sequence<T>* Append(const T& item) override;
    Sequence<T>* Prepend(const T& item) override;
    Sequence<T>* InsertAt(const T& item, int index) override;

    Sequence<T>* GetSubsequence(int startIndex, int endIndex) const override;
    Sequence<T>* Clone() const override;

private:
    MutableListSequence(const MutableListSequence<T>& source, int startIndex, int endIndex);
};

template<typename T>
MutableListSequence<T>::MutableListSequence() : ListSequence<T>() {}

template<typename T>
MutableListSequence<T>::MutableListSequence(const T *items, int size) : ListSequence<T>(items, size) {}

template<typename T>
MutableListSequence<T>::MutableListSequence(const LinkedList<T> &list) : ListSequence<T>(list) {}

template<typename T>
MutableListSequence<T>::MutableListSequence(const MutableListSequence<T>& other)
    : ListSequence<T>(other) {}

template<typename T>
MutableListSequence<T>& MutableListSequence<T>::operator=(const MutableListSequence<T>& other) {
    if (this != &other) {
        ListSequence<T>::operator=(other);
    }
    return *this;
}

template<typename T>
Sequence<T>* MutableListSequence<T>::Append(const T& item) {
    ListSequence<T>::Append(item);
    return this;
}

template<typename T>
Sequence<T>* MutableListSequence<T>::Prepend(const T& item) {
    ListSequence<T>::Prepend(item);
    return this;
}

template<typename T>
Sequence<T>* MutableListSequence<T>::InsertAt(const T& item, int index) {
    ListSequence<T>::InsertAt(item, index);
    return this;
}

template<typename T>
Sequence<T>* MutableListSequence<T>::GetSubsequence(int startIndex, int endIndex) const {
    return new MutableListSequence<T>(*this, startIndex, endIndex);
}

template<typename T>
MutableListSequence<T>::MutableListSequence(const MutableListSequence<T>& source, int startIndex, int endIndex)
    : ListSequence<T>(source, startIndex, endIndex) {}

template<typename T>
Sequence<T>* MutableListSequence<T>::Clone() const {
    return new MutableListSequence<T>(*this);
}


#endif
