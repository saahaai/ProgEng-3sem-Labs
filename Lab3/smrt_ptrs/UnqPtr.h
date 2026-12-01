#ifndef PROGRAMENGENIRING_UNQPTR_H
#define PROGRAMENGENIRING_UNQPTR_H

#include "../errors/exceptions.h"

#include <cstddef>
#include <type_traits>
#include <utility>


template <typename T>
class UnqPtr;

template <typename T, typename... Args>
UnqPtr<T> MakeUnq(Args&&... args);

template <typename T>
UnqPtr<T[]> MakeUnqArray(std::size_t size);


template <typename T>
class UnqPtr {
    static_assert(
        !std::is_array_v<T>,
        "Для массива используйте UnqPtr<T[]>"
    );

private:
    template <typename U, typename... Args>
    friend UnqPtr<U> MakeUnq(Args&&... args);


    T* data_;


    UnqPtr(T* data) noexcept
        : data_(data) {}


public:
    UnqPtr(std::nullptr_t = nullptr) noexcept
        : data_(nullptr) {}


    UnqPtr(const UnqPtr&) = delete;

    UnqPtr& operator=(const UnqPtr&) = delete;


    UnqPtr(UnqPtr&& other) noexcept
        : data_(other.Release()) {}


    UnqPtr& operator=(UnqPtr&& other) noexcept {
        if (this != &other) {
            UnqPtr temp(std::move(other));
            Swap(temp);
        }

        return *this;
    }


    template <
        typename U,
        typename = std::enable_if_t<
            std::is_convertible_v<U*, T*>
        >
    >
    UnqPtr(UnqPtr<U>&& other) noexcept
        : data_(other.Release()) {}


    template <
        typename U,
        typename = std::enable_if_t<
            std::is_convertible_v<U*, T*>
        >
    >
    UnqPtr& operator=(UnqPtr<U>&& other) noexcept {
        UnqPtr temp(std::move(other));
        Swap(temp);

        return *this;
    }


    ~UnqPtr() noexcept {
        delete data_;
    }


    T* Get() const noexcept {
        return data_;
    }


    T* Release() noexcept {
        T* result = data_;
        data_ = nullptr;

        return result;
    }


    void Reset(std::nullptr_t = nullptr) noexcept {
        delete data_;
        data_ = nullptr;
    }


    void Swap(UnqPtr& other) noexcept {
        T* temp = data_;
        data_ = other.data_;
        other.data_ = temp;
    }


    T& operator*() const {
        if (data_ == nullptr) {
            throw NullPointerException(
                "UnqPtr: разыменование пустого указателя"
            );
        }

        return *data_;
    }


    T* operator->() const {
        if (data_ == nullptr) {
            throw NullPointerException(
                "UnqPtr: обращение через пустой указатель"
            );
        }

        return data_;
    }


    operator bool() const noexcept {
        return data_ != nullptr;
    }
};



template <typename T>
class UnqPtr<T[]> {
private:
    template <typename U>
    friend UnqPtr<U[]> MakeUnqArray(std::size_t size);


    T* data_;


    UnqPtr(T* data) noexcept
        : data_(data) {}


public:
    UnqPtr(std::nullptr_t = nullptr) noexcept
        : data_(nullptr) {}


    UnqPtr(const UnqPtr&) = delete;

    UnqPtr& operator=(const UnqPtr&) = delete;


    UnqPtr(UnqPtr&& other) noexcept
        : data_(other.Release()) {}


    UnqPtr& operator=(UnqPtr&& other) noexcept {
        if (this != &other) {
            UnqPtr temp(std::move(other));
            Swap(temp);
        }

        return *this;
    }


    ~UnqPtr() noexcept {
        delete[] data_;
    }


    T* Get() const noexcept {
        return data_;
    }


    T* Release() noexcept {
        T* result = data_;
        data_ = nullptr;

        return result;
    }


    void Reset(std::nullptr_t = nullptr) noexcept {
        delete[] data_;
        data_ = nullptr;
    }


    void Swap(UnqPtr& other) noexcept {
        T* temp = data_;
        data_ = other.data_;
        other.data_ = temp;
    }


    T& operator[](std::size_t index) const {
        if (data_ == nullptr) {
            throw NullPointerException(
                "UnqPtr: обращение к пустому массиву"
            );
        }

        return data_[index];
    }


    operator bool() const noexcept {
        return data_ != nullptr;
    }
};



template <typename T, typename... Args>
UnqPtr<T> MakeUnq(Args&&... args) {
    static_assert(
        !std::is_array_v<T>,
        "Для массива используйте MakeUnqArray"
    );

    return UnqPtr<T>(
        new T(std::forward<Args>(args)...)
    );
}


template <typename T>
UnqPtr<T[]> MakeUnqArray(std::size_t size) {
    return UnqPtr<T[]>(
        new T[size]()
    );
}


#endif
