#ifndef LABARATORNAYA2_MUTABLEARRAYSEQUENCE_H
#define LABARATORNAYA2_MUTABLEARRAYSEQUENCE_H

#include "ArraySequence.h"

template <typename T>
class MutableArraySequence : public ArraySequence<T> {
public:
    MutableArraySequence();
    MutableArraySequence(const T* items, int size);
    explicit MutableArraySequence(const DynamicArray<T>& array);
    MutableArraySequence(const MutableArraySequence<T>& other);
    MutableArraySequence<T>& operator=(const MutableArraySequence<T>& other);

    MutableArraySequence(MutableArraySequence<T>&& other) = default;
    MutableArraySequence<T>& operator=(MutableArraySequence<T>&& other) = default;
    ~MutableArraySequence() override = default;

    Sequence<T>* Append(const T& item) override;
    Sequence<T>* Prepend(const T& item) override;
    Sequence<T>* InsertAt(const T& item, int index) override;

    Sequence<T>* GetSubsequence(int startIndex, int endIndex) const override;
    Sequence<T>* Clone() const override;

private:
    MutableArraySequence(const MutableArraySequence<T>& source, int startIndex, int endIndex);
};

template<typename T>
MutableArraySequence<T>::MutableArraySequence() : ArraySequence<T>() {}

template<typename T>
MutableArraySequence<T>::MutableArraySequence(const T *items, int size) : ArraySequence<T>(items, size) {}


template<typename T>
MutableArraySequence<T>::MutableArraySequence(const DynamicArray<T>& array) : ArraySequence<T>(array) {}

template<typename T>
MutableArraySequence<T>::MutableArraySequence(const MutableArraySequence<T>& other)
    : ArraySequence<T>(other) {}

template<typename T>
MutableArraySequence<T>& MutableArraySequence<T>::operator=(const MutableArraySequence<T> &other) {
    if (this != &other) {
        ArraySequence<T>::operator=(other);
    }
    return *this;
}

template<typename T>
Sequence<T>* MutableArraySequence<T>::Append(const T& item) {
    ArraySequence<T>::Append(item);
    return this;
}

template<typename T>
Sequence<T>* MutableArraySequence<T>::Prepend(const T& item) {
    ArraySequence<T>::Prepend(item);
    return this;
}

template<typename T>
Sequence<T>* MutableArraySequence<T>::InsertAt(const T& item, int index) {
    ArraySequence<T>::InsertAt(item, index);
    return this;
}

template<typename T>
Sequence<T> *MutableArraySequence<T>::GetSubsequence(int startIndex, int endIndex) const {
    return new MutableArraySequence<T>(*this, startIndex, endIndex);
}

template<typename T>
MutableArraySequence<T>::MutableArraySequence(const MutableArraySequence<T>& source, int startIndex, int endIndex)
    : ArraySequence<T>(source, startIndex, endIndex) {}

template<typename T>
Sequence<T> *MutableArraySequence<T>::Clone() const {
    return new MutableArraySequence<T>(*this);
}

#endif
