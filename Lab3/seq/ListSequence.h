#ifndef LABARATORNAYA2_LISTSEQUENCE_H
#define LABARATORNAYA2_LISTSEQUENCE_H

#include "Sequence.h"
#include "LinkedList.h"
#include "../errors/exceptions.h"
#include <limits>

template <typename T>
class ListSequence : public Sequence<T> {
public:
    ListSequence() = default;
    ListSequence(const T* items, int size);
    explicit ListSequence(const LinkedList<T>& list);
    ListSequence(const ListSequence<T>& other) = default;
    ListSequence<T>& operator=(const ListSequence<T>& other) = default;
    ListSequence(ListSequence<T>&& other) = default;
    ListSequence<T>& operator=(ListSequence<T>&& other) = default;
    ~ListSequence() override = default;

    T GetFirst() const override;
    T GetLast() const override;
    T Get(int index) const override;
    T operator[](int index) const;

    int GetLength() const override;

    Sequence<T>* GetSubsequence(int startIndex, int endIndex) const override;

    Sequence<T>* Append(const T& item) override;
    Sequence<T>* Prepend(const T& item) override;
    Sequence<T>* InsertAt(const T& item, int index) override;
    Sequence<T>* RemoveAt(int index) override;
    void ForEach(const std::function<void(const T&)>& action) const override;

    Sequence<T>* Concat(const Sequence<T>* other) const override;

    Sequence<T>* Clone() const override;

protected:
    ListSequence(const ListSequence<T>& source, int startIndex, int endIndex);

private:
    LinkedList<T> items_;
};

template<typename T>
ListSequence<T>::ListSequence(const T* items, int size)
    : items_(items, size) {}

template<typename T>
ListSequence<T>::ListSequence(const LinkedList<T>& list)
    : items_(list) {}

template<typename T>
T ListSequence<T>::GetFirst() const {
    return items_.GetFirst();
}

template<typename T>
T ListSequence<T>::GetLast() const {
    return items_.GetLast();
}

template<typename T>
T ListSequence<T>::Get(int index) const {
    return items_.Get(index);
}

template<typename T>
T ListSequence<T>::operator[](int index) const {
    return Get(index);
}

template<typename T>
int ListSequence<T>::GetLength() const {
    return items_.GetSize();
}

template<typename T>
ListSequence<T>::ListSequence(const ListSequence<T>& source, int startIndex, int endIndex)
    : items_(source.items_.Slice(startIndex, endIndex)) {}

template<typename T>
Sequence<T>* ListSequence<T>::GetSubsequence(int startIndex, int endIndex) const {
    return new ListSequence<T>(*this, startIndex, endIndex);
}

template<typename T>
Sequence<T>* ListSequence<T>::Append(const T& item) {
    items_.Append(item);
    return this;
}

template<typename T>
Sequence<T>* ListSequence<T>::Prepend(const T& item) {
    items_.Prepend(item);
    return this;
}

template<typename T>
Sequence<T>* ListSequence<T>::InsertAt(const T& item, int index) {
    items_.InsertAt(item, index);
    return this;
}

template<typename T>
Sequence<T>* ListSequence<T>::RemoveAt(int index) {
    items_.RemoveAt(index);
    return this;
}

template<typename T>
void ListSequence<T>::ForEach(const std::function<void(const T&)>& action) const {
    items_.ForEach(action);
}

template<typename T>
Sequence<T>* ListSequence<T>::Concat(const Sequence<T>* other) const {
    if (other == nullptr) {
        throw NullPointerException("ListSeq::Concat - передан nullptr");
    }
    if (other->GetLength() > std::numeric_limits<int>::max() - GetLength()) {
        throw OverflowException("ListSeq::Concat - переполнение размера результата");
    }

    Sequence<T>* result = Clone();
    try {
        other->ForEach([result](const T& item) { result->Append(item); });
    } catch (...) {
        delete result;
        throw;
    }
    return result;
}

template<typename T>
Sequence<T>* ListSequence<T>::Clone() const {
    return new ListSequence<T>(*this);
}

#endif
