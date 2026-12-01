#ifndef LABARATORNAYA2_ARRAYSEQUENCE_H
#define LABARATORNAYA2_ARRAYSEQUENCE_H

#include "Sequence.h"
#include "DynamicArray.h"
#include "../errors/exceptions.h"

#include <limits>
#include <utility>

template <typename T>
class ArraySequence : public Sequence<T> {
public:
    ArraySequence() = default;
    ArraySequence(const T* items, int size);
    explicit ArraySequence(const DynamicArray<T>& array);
    ArraySequence(const ArraySequence<T>& other);
    ArraySequence<T>& operator=(const ArraySequence<T>& other);
    ArraySequence(ArraySequence<T>&& other);
    ArraySequence<T>& operator=(ArraySequence<T>&& other);
    ~ArraySequence() override = default;

    T GetFirst() const override;
    T GetLast() const override;
    T Get(int index) const override;
    T operator[](int index) const;

    int GetLength() const override;
    int GetCapacity() const;

    Sequence<T>* GetSubsequence(int startIndex, int endIndex) const override;

    Sequence<T>* Append(const T& item) override;
    Sequence<T>* Prepend(const T& item) override;
    Sequence<T>* InsertAt(const T& item, int index) override;
    Sequence<T>* RemoveAt(int index) override;
    void ForEach(const std::function<void(const T&)>& action) const override;

    Sequence<T>* Concat(const Sequence<T>* other) const override;

    Sequence<T>* Clone() const override;

protected:
    ArraySequence(const ArraySequence<T>& source, int startIndex, int endIndex);

private:
    DynamicArray<T> items_;
    mutable bool traversing_ = false;

    void CheckMutation() const;
};

template<typename T>
ArraySequence<T>::ArraySequence(const T* items, int size)
    : items_(items, size) {}

template<typename T>
ArraySequence<T>::ArraySequence(const DynamicArray<T>& array)
    : items_(array) {}

template<typename T>
ArraySequence<T>::ArraySequence(const ArraySequence<T>& other)
    : items_(other.items_) {}

template<typename T>
ArraySequence<T>& ArraySequence<T>::operator=(const ArraySequence<T>& other) {
    if (this != &other) {
        CheckMutation();
        items_ = other.items_;
    }
    return *this;
}

template<typename T>
ArraySequence<T>::ArraySequence(ArraySequence<T>&& other) {
    *this = std::move(other);
}

template<typename T>
ArraySequence<T>& ArraySequence<T>::operator=(ArraySequence<T>&& other) {
    if (this != &other) {
        CheckMutation();
        other.CheckMutation();
        items_ = std::move(other.items_);
    }
    return *this;
}

template<typename T>
T ArraySequence<T>::GetFirst() const {
    if (GetLength() == 0) {
        throw EmptyContainerException("ArraySequence::GetFirst - пустая последовательность");
    }

    return items_.Get(0);
}

template<typename T>
T ArraySequence<T>::GetLast() const {
    if (GetLength() == 0) {
        throw EmptyContainerException("ArraySequence::GetLast - пустая последовательность");
    }

    return items_.Get(GetLength() - 1);
}

template<typename T>
T ArraySequence<T>::Get(int index) const {
    return items_.Get(index);
}

template<typename T>
T ArraySequence<T>::operator[](int index) const {
    return Get(index);
}

template<typename T>
int ArraySequence<T>::GetLength() const {
    return items_.GetSize();
}

template<typename T>
int ArraySequence<T>::GetCapacity() const {
    return items_.GetCapacity();
}

template<typename T>
ArraySequence<T>::ArraySequence(const ArraySequence<T>& source, int startIndex, int endIndex) {
    if (startIndex < 0 || endIndex < 0) {
        throw IndexOutOfRangeException("ArrSeq::GetSubsequence - отрицательный индекс");
    }
    if (startIndex > endIndex) {
        throw InvalidArgumentException("ArrSeq::GetSubsequence - startIndex > endIndex");
    }
    if (endIndex >= source.GetLength()) {
        throw IndexOutOfRangeException("ArrSeq::GetSubsequence - выход за пределы последовательности");
    }

    items_.Reserve(endIndex - startIndex + 1);
    for (int i = startIndex; i <= endIndex; ++i) {
        items_.push_back(source.items_.GetRef(i));
    }
}

template<typename T>
Sequence<T>* ArraySequence<T>::GetSubsequence(int startIndex, int endIndex) const {
    return new ArraySequence<T>(*this, startIndex, endIndex);
}

template<typename T>
Sequence<T>* ArraySequence<T>::Append(const T& item) {
    CheckMutation();
    items_.push_back(item);
    return this;
}

template<typename T>
Sequence<T>* ArraySequence<T>::Prepend(const T& item) {
    return ArraySequence<T>::InsertAt(item, 0);
}

template<typename T>
Sequence<T>* ArraySequence<T>::InsertAt(const T& item, int index) {
    CheckMutation();
    const int length = GetLength();
    if (index < 0 || index > length) {
        throw IndexOutOfRangeException("ArrSeq::InsertAt - выход за пределы последовательности");
    }
    if (index == length) {
        return Append(item);
    }

    const T value(item);
    // push_back проверяет переполнение и копирует последний элемент до переноса буфера.
    items_.push_back(items_.GetRef(length - 1));
    for (int i = length - 1; i > index; --i) {
        items_.Set(i, items_.GetRef(i - 1));
    }
    items_.Set(index, value);
    return this;
}

template<typename T>
Sequence<T>* ArraySequence<T>::RemoveAt(int index) {
    CheckMutation();
    const int length = GetLength();
    if (index < 0 || index >= length) {
        throw IndexOutOfRangeException("ArrSeq::RemoveAt - выход за пределы последовательности");
    }

    for (int i = index; i < length - 1; ++i) {
        items_.Set(i, items_.GetRef(i + 1));
    }
    items_.pop_back();
    return this;
}

template<typename T>
void ArraySequence<T>::ForEach(const std::function<void(const T&)>& action) const {
    const bool wasTraversing = std::exchange(traversing_, true);
    try {
        for (int i = 0; i < GetLength(); ++i) {
            action(items_.GetRef(i));
        }
    } catch (...) {
        traversing_ = wasTraversing;
        throw;
    }
    traversing_ = wasTraversing;
}

template<typename T>
void ArraySequence<T>::CheckMutation() const {
    if (traversing_) {
        throw InvalidArgumentException("ArraySequence: изменение последовательности во время обхода");
    }
}

template<typename T>
Sequence<T>* ArraySequence<T>::Concat(const Sequence<T>* other) const {
    if (other == nullptr) {
        throw NullPointerException("ArrSeq::Concat - передан nullptr");
    }
    if (other->GetLength() > std::numeric_limits<int>::max() - GetLength()) {
        throw OverflowException("ArrSeq::Concat - переполнение размера результата");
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
Sequence<T>* ArraySequence<T>::Clone() const {
    return new ArraySequence<T>(*this);
}

#endif
