#ifndef LABARATORNAYA2_DYNAMICARRAY_H
#define LABARATORNAYA2_DYNAMICARRAY_H

#include "../errors/exceptions.h"
#include <limits>
#include <type_traits>
#include <utility>

template <typename T>
class DynamicArray {
public:
    DynamicArray();
    explicit DynamicArray(int size);
    DynamicArray(int size, const T& value);
    DynamicArray(const T* data, int size);
    DynamicArray(const DynamicArray<T>& other);
    DynamicArray& operator=(const DynamicArray<T>& other);
    DynamicArray(DynamicArray<T>&& other) noexcept;
    DynamicArray& operator=(DynamicArray<T>&& other) noexcept;
    ~DynamicArray();

    T Get(int index) const;
    T operator[](int index) const;
    void Set(int index, const T& value);

    T& GetRef(int index);
    const T& GetRef(int index) const;
    T& operator[](int index);

    int GetSize() const;
    int GetCapacity() const;
    void Reserve(int newCapacity);
    void Resize(int newSize);

    void push_back(const T& value);
    void push_back(T&& value);
    void pop_back();

private:
    T* data_;
    int size_;
    int capacity_;

    void CheckAllocationSize(int size) const;
    int NextCapacity(int required) const;
    void CheckIndex(int index) const;
    void Swap(DynamicArray<T>& other) noexcept;
    void TransferTo(T* newData);
    template <typename U>
    void Append(U&& value);
};

template <typename T>
DynamicArray<T>::DynamicArray()
    : data_(nullptr), size_(0), capacity_(0) {}

template <typename T>
void DynamicArray<T>::CheckAllocationSize(int size) const {
    if (size < 0) {
        throw InvalidArgumentException("DynamicArray: размер меньше 0");
    }

    const int maxElements = static_cast<int>(
        static_cast<unsigned long long>(std::numeric_limits<int>::max()) / sizeof(T));
    if (size > maxElements) {
        throw OverflowException("DynamicArray: переполнение размера выделяемой памяти");
    }
}

template <typename T>
int DynamicArray<T>::NextCapacity(int required) const {
    CheckAllocationSize(required);
    const int limit = static_cast<int>(
        static_cast<unsigned long long>(std::numeric_limits<int>::max()) / sizeof(T));

    int result = (capacity_ == 0) ? 1 : capacity_;
    while (result < required) {
        if (result > limit / 2) {
            result = limit;
            break;
        }
        result *= 2;
    }
    return result;
}

template <typename T>
void DynamicArray<T>::CheckIndex(int index) const {
    if (index < 0 || index >= size_) {
        throw IndexOutOfRangeException("DynamicArray: выход за границы массива");
    }
}

template <typename T>
void DynamicArray<T>::Swap(DynamicArray<T>& other) noexcept {
    T* oldData = data_;
    data_ = other.data_;
    other.data_ = oldData;

    int oldSize = size_;
    size_ = other.size_;
    other.size_ = oldSize;

    int oldCapacity = capacity_;
    capacity_ = other.capacity_;
    other.capacity_ = oldCapacity;
}

template <typename T>
DynamicArray<T>::DynamicArray(int size)
    : data_(nullptr), size_(0), capacity_(0) {
    CheckAllocationSize(size);
    data_ = (size == 0) ? nullptr : new T[size]();
    size_ = size;
    capacity_ = size;
}

template <typename T>
DynamicArray<T>::DynamicArray(int size, const T& value)
    : data_(nullptr), size_(0), capacity_(0) {
    CheckAllocationSize(size);
    T* newData = (size == 0) ? nullptr : new T[size]();
    try {
        for (int i = 0; i < size; ++i) {
            newData[i] = value;
        }
    } catch (...) {
        delete[] newData;
        throw;
    }
    data_ = newData;
    size_ = size;
    capacity_ = size;
}

template <typename T>
DynamicArray<T>::DynamicArray(const T* data, int size)
    : data_(nullptr), size_(0), capacity_(0) {
    CheckAllocationSize(size);
    if (data == nullptr && size > 0) {
        throw NullPointerException("DynamicArray: передан nullptr при ненулевом размере");
    }
    T* newData = (size == 0) ? nullptr : new T[size]();
    try {
        for (int i = 0; i < size; ++i) {
            newData[i] = data[i];
        }
    } catch (...) {
        delete[] newData;
        throw;
    }
    data_ = newData;
    size_ = size;
    capacity_ = size;
}

template <typename T>
DynamicArray<T>::DynamicArray(const DynamicArray<T>& other)
    : data_(nullptr), size_(0), capacity_(0) {
    CheckAllocationSize(other.size_);
    T* newData = (other.size_ == 0) ? nullptr : new T[other.size_]();
    try {
        for (int i = 0; i < other.size_; ++i) {
            newData[i] = other.data_[i];
        }
    } catch (...) {
        delete[] newData;
        throw;
    }
    data_ = newData;
    size_ = other.size_;
    capacity_ = other.size_;
}

template <typename T>
DynamicArray<T>& DynamicArray<T>::operator=(const DynamicArray<T>& other) {
    if (this != &other) {
        DynamicArray<T> copy(other);
        Swap(copy);
    }
    return *this;
}

template <typename T>
DynamicArray<T>::DynamicArray(DynamicArray<T>&& other) noexcept
    : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
    other.data_ = nullptr;
    other.size_ = 0;
    other.capacity_ = 0;
}

template <typename T>
DynamicArray<T>& DynamicArray<T>::operator=(DynamicArray<T>&& other) noexcept {
    if (this != &other) {
        delete[] data_;
        data_ = other.data_;
        size_ = other.size_;
        capacity_ = other.capacity_;
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
    }
    return *this;
}

template <typename T>
DynamicArray<T>::~DynamicArray() {
    delete[] data_;
}

template <typename T>
T DynamicArray<T>::Get(int index) const {
    CheckIndex(index);
    return data_[index];
}

template <typename T>
T DynamicArray<T>::operator[](int index) const {
    return Get(index);
}

template <typename T>
T& DynamicArray<T>::operator[](int index) {
    return GetRef(index);
}

template <typename T>
T& DynamicArray<T>::GetRef(int index) {
    CheckIndex(index);
    return data_[index];
}

template <typename T>
const T& DynamicArray<T>::GetRef(int index) const {
    CheckIndex(index);
    return data_[index];
}

template <typename T>
void DynamicArray<T>::Set(int index, const T& value) {
    CheckIndex(index);
    data_[index] = value;
}

template <typename T>
int DynamicArray<T>::GetSize() const {
    return size_;
}

template <typename T>
int DynamicArray<T>::GetCapacity() const {
    return capacity_;
}

template <typename T>
void DynamicArray<T>::TransferTo(T* newData) {
    for (int i = 0; i < size_; ++i) {
        if constexpr (std::is_nothrow_move_assignable_v<T> || !std::is_copy_assignable_v<T>)
            newData[i] = std::move(data_[i]);
        else
            newData[i] = data_[i];
    }
}

template <typename T>
void DynamicArray<T>::Reserve(int newCapacity) {
    CheckAllocationSize(newCapacity);
    if (newCapacity <= capacity_) {
        return;
    }

    T* newData = new T[newCapacity]();
    try {
        TransferTo(newData);
    } catch (...) {
        delete[] newData;
        throw;
    }

    delete[] data_;
    data_ = newData;
    capacity_ = newCapacity;
}

template <typename T>
void DynamicArray<T>::Resize(int newSize) {
    CheckAllocationSize(newSize);
    if (newSize == 0) {
        delete[] data_;
        data_ = nullptr;
        size_ = 0;
        capacity_ = 0;
        return;
    }

    if (newSize > capacity_) {
        Reserve(NextCapacity(newSize));
    } else if (newSize > size_) {
        for (int i = size_; i < newSize; ++i) {
            data_[i] = T{};
        }
    } else if (newSize < size_) {
        for (int i = newSize; i < size_; ++i) {
            data_[i] = T{};
        }
    }
    size_ = newSize;
}

template <typename T>
void DynamicArray<T>::push_back(const T& value) {
    Append(value);
}

template <typename T>
void DynamicArray<T>::push_back(T&& value) {
    if constexpr (std::is_move_assignable_v<T>)
        Append(std::move(value));
    else
        Append(value);
}

template <typename T>
template <typename U>
void DynamicArray<T>::Append(U&& value) {
    if (size_ == std::numeric_limits<int>::max()) {
        throw OverflowException("DynamicArray::push_back: переполнение размера");
    }
    CheckAllocationSize(size_ + 1);

    if (size_ == capacity_) {
        const int newCapacity = NextCapacity(size_ + 1);
        T* newData = new T[newCapacity]();
        try {
            // value может ссылаться на элемент старого массива.
            newData[size_] = std::forward<U>(value);
            TransferTo(newData);
        } catch (...) {
            delete[] newData;
            throw;
        }

        delete[] data_;
        data_ = newData;
        capacity_ = newCapacity;
    } else {
        data_[size_] = std::forward<U>(value);
    }
    ++size_;
}

template <typename T>
void DynamicArray<T>::pop_back() {
    if (size_ == 0) {
        throw EmptyContainerException("DynamicArray::pop_back: массив пуст");
    }
    data_[size_ - 1] = T{};
    --size_;
}

#endif
