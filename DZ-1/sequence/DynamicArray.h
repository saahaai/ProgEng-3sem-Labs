#ifndef PROGRAMENGENIRING_DYNAMICARRAY_H
#define PROGRAMENGENIRING_DYNAMICARRAY_H

#include "../errs/exceptions.h"
#include "../smrt_ptrs/UnqPtr.h"

#include <cstddef>
#include <limits>
#include <utility>


template <typename T>
class DynamicArray {
public:
    DynamicArray();
    DynamicArray(int size);
    DynamicArray(int size, const T& value);
    DynamicArray(const T* data, int size);

    DynamicArray(const DynamicArray<T>& other);
    DynamicArray& operator=(const DynamicArray<T>& other);

    DynamicArray(DynamicArray<T>&& other) noexcept;
    DynamicArray& operator=(DynamicArray<T>&& other) noexcept;

    ~DynamicArray() = default;


    T Get(int index) const;
    T operator[](int index) const;

    void Set(int index, const T& value);


    int GetSize() const;

    void Resize(int newSize);

    void push_back(const T& value);

    void pop_back();


private:
    UnqPtr<T[]> data_;
    int size_;


    void CheckAllocationSize(int size) const;
};


template <typename T>
DynamicArray<T>::DynamicArray()
    : data_(nullptr),
      size_(0) {}


template <typename T>
void DynamicArray<T>::CheckAllocationSize(int size) const {
    if (size < 0) {
        throw InvalidArgumentException(
            "DynamicArray: размер меньше 0"
        );
    }

    std::size_t maxElements =
        std::numeric_limits<std::size_t>::max() / sizeof(T);

    if (static_cast<std::size_t>(size) > maxElements) {
        throw OverflowException(
            "DynamicArray: переполнение размера выделяемой памяти"
        );
    }
}


template <typename T>
DynamicArray<T>::DynamicArray(int size)
    : data_(nullptr),
      size_(size) {

    CheckAllocationSize(size_);

    if (size_ > 0) {
        data_ = MakeUnqArray<T>(size_);
    }
}


template <typename T>
DynamicArray<T>::DynamicArray(
    int size,
    const T& value
)
    : data_(nullptr),
      size_(size) {

    CheckAllocationSize(size_);

    if (size_ > 0) {
        data_ = MakeUnqArray<T>(size_);
    }

    for (int i = 0; i < size_; ++i) {
        data_[i] = value;
    }
}


template <typename T>
DynamicArray<T>::DynamicArray(
    const T* data,
    int size
)
    : data_(nullptr),
      size_(size) {

    CheckAllocationSize(size_);

    if (data == nullptr && size_ > 0) {
        throw NullPointerException(
            "DynamicArray: передан nullptr при ненулевом размере"
        );
    }

    if (size_ > 0) {
        data_ = MakeUnqArray<T>(size_);
    }

    for (int i = 0; i < size_; ++i) {
        data_[i] = data[i];
    }
}


template <typename T>
DynamicArray<T>::DynamicArray(
    const DynamicArray<T>& other
)
    : data_(nullptr),
      size_(other.size_) {

    CheckAllocationSize(size_);

    if (size_ > 0) {
        data_ = MakeUnqArray<T>(size_);
    }

    for (int i = 0; i < size_; ++i) {
        data_[i] = other.data_[i];
    }
}


template <typename T>
DynamicArray<T>& DynamicArray<T>::operator=(
    const DynamicArray<T>& other
) {
    if (this == &other) {
        return *this;
    }

    CheckAllocationSize(other.size_);

    UnqPtr<T[]> newData;

    if (other.size_ > 0) {
        newData = MakeUnqArray<T>(other.size_);
    }

    for (int i = 0; i < other.size_; ++i) {
        newData[i] = other.data_[i];
    }

    data_ = std::move(newData);
    size_ = other.size_;

    return *this;
}


template <typename T>
DynamicArray<T>::DynamicArray(
    DynamicArray<T>&& other
) noexcept
    : data_(std::move(other.data_)),
      size_(other.size_) {

    other.size_ = 0;
}


template <typename T>
DynamicArray<T>& DynamicArray<T>::operator=(
    DynamicArray<T>&& other
) noexcept {

    if (this != &other) {
        data_ = std::move(other.data_);
        size_ = other.size_;

        other.size_ = 0;
    }

    return *this;
}


template <typename T>
T DynamicArray<T>::Get(int index) const {
    if (index < 0 || index >= size_) {
        throw IndexOutOfRangeException(
            "DynamicArray::Get - выход за границы массива"
        );
    }

    return data_[index];
}


template <typename T>
T DynamicArray<T>::operator[](int index) const {
    return Get(index);
}


template <typename T>
void DynamicArray<T>::Set(
    int index,
    const T& value
) {
    if (index < 0 || index >= size_) {
        throw IndexOutOfRangeException(
            "DynamicArray::Set - выход за границы массива"
        );
    }

    data_[index] = value;
}


template <typename T>
int DynamicArray<T>::GetSize() const {
    return size_;
}


template <typename T>
void DynamicArray<T>::Resize(int newSize) {
    CheckAllocationSize(newSize);

    if (newSize == size_) {
        return;
    }

    UnqPtr<T[]> newData;

    if (newSize > 0) {
        newData = MakeUnqArray<T>(newSize);
    }

    int copyCount =
        newSize < size_
        ? newSize
        : size_;

    for (int i = 0; i < copyCount; ++i) {
        newData[i] = data_[i];
    }

    data_ = std::move(newData);
    size_ = newSize;
}


template <typename T>
void DynamicArray<T>::push_back(
    const T& value
) {
    if (
        size_ ==
        std::numeric_limits<int>::max()
    ) {
        throw OverflowException(
            "DynamicArray::push_back - переполнение размера массива"
        );
    }

    int newSize = size_ + 1;

    CheckAllocationSize(newSize);

    UnqPtr<T[]> newData =
        MakeUnqArray<T>(newSize);

    for (int i = 0; i < size_; ++i) {
        newData[i] = data_[i];
    }

    newData[size_] = value;

    data_ = std::move(newData);
    size_ = newSize;
}


template <typename T>
void DynamicArray<T>::pop_back() {
    if (size_ == 0) {
        throw EmptyContainerException(
            "DynamicArray::pop_back - пустой массив"
        );
    }

    int newSize = size_ - 1;

    UnqPtr<T[]> newData;

    if (newSize > 0) {
        newData = MakeUnqArray<T>(newSize);
    }

    for (int i = 0; i < newSize; ++i) {
        newData[i] = data_[i];
    }

    data_ = std::move(newData);
    size_ = newSize;
}


#endif