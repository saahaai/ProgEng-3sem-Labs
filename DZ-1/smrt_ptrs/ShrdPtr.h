#ifndef PROGRAMENGENIRING_SHRDPTR_H
#define PROGRAMENGENIRING_SHRDPTR_H

#include "../errs/exceptions.h"
#include "ControlBlock.h"

#include <cstddef>
#include <type_traits>
#include <utility>


template <typename T>
class ShrdPtr;

template <typename T>
class WeakPtr;

template <typename T, typename... Args>
ShrdPtr<T> MakeShrd(Args&&... args);

template <typename T>
ShrdPtr<T[]> MakeShrdArray(std::size_t size);


template <typename T>
class ShrdPtr {
private:
    template <typename U>
    friend class ShrdPtr;

    template <typename U>
    friend class WeakPtr;

    template <typename U, typename... Args>
    friend ShrdPtr<U> MakeShrd(Args&&... args);


    T* data_;
    ControlBlock* block_;


    static void DeleteObject(void* ptr) {
        delete static_cast<T*>(ptr);
    }


    ShrdPtr(T* data)
        : data_(data),
          block_(nullptr) {

        if (data_ == nullptr) {
            return;
        }

        try {
            block_ = new ControlBlock(
                data_,
                &DeleteObject
            );
        }
        catch (...) {
            delete data_;
            data_ = nullptr;
            throw;
        }
    }


    ShrdPtr(T* data, ControlBlock* block) noexcept
        : data_(data),
          block_(block) {

        if (block_ != nullptr) {
            ++block_->strong_;
        }
    }


    void ReleaseCurrent() noexcept {
        if (block_ == nullptr) {
            return;
        }

        ControlBlock* block = block_;

        data_ = nullptr;
        block_ = nullptr;

        --block->strong_;

        if (block->strong_ == 0) {
            void* ptr = block->ptr_;
            void (*deleter)(void*) = block->deleter_;

            bool hasWeakPointers = block->weak_ > 0;

            block->ptr_ = nullptr;

            deleter(ptr);

            if (!hasWeakPointers) {
                delete block;
            }
        }
    }


public:
    ShrdPtr(std::nullptr_t = nullptr) noexcept
        : data_(nullptr),
          block_(nullptr) {}


    ShrdPtr(const ShrdPtr& other) noexcept
        : data_(other.data_),
          block_(other.block_) {

        if (block_ != nullptr) {
            ++block_->strong_;
        }
    }


    template <
        typename U,
        typename = std::enable_if_t<
            std::is_convertible_v<U*, T*>
        >
    >
    ShrdPtr(const ShrdPtr<U>& other) noexcept
        : data_(other.data_),
          block_(other.block_) {

        if (block_ != nullptr) {
            ++block_->strong_;
        }
    }


    ShrdPtr(ShrdPtr&& other) noexcept
        : data_(other.data_),
          block_(other.block_) {

        other.data_ = nullptr;
        other.block_ = nullptr;
    }


    template <
        typename U,
        typename = std::enable_if_t<
            std::is_convertible_v<U*, T*>
        >
    >
    ShrdPtr(ShrdPtr<U>&& other) noexcept
        : data_(other.data_),
          block_(other.block_) {

        other.data_ = nullptr;
        other.block_ = nullptr;
    }


    ShrdPtr& operator=(const ShrdPtr& other) noexcept {
        if (this != &other) {
            ShrdPtr temp(other);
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
    ShrdPtr& operator=(const ShrdPtr<U>& other) noexcept {
        ShrdPtr temp(other);
        Swap(temp);

        return *this;
    }


    ShrdPtr& operator=(ShrdPtr&& other) noexcept {
        if (this != &other) {
            ShrdPtr temp(std::move(other));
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
    ShrdPtr& operator=(ShrdPtr<U>&& other) noexcept {
        ShrdPtr temp(std::move(other));
        Swap(temp);

        return *this;
    }


    ~ShrdPtr() noexcept {
        ReleaseCurrent();
    }


    T* Get() const noexcept {
        return data_;
    }


    unsigned int UseCount() const noexcept {
        if (block_ == nullptr) {
            return 0;
        }

        return block_->strong_;
    }


    void Reset() noexcept {
        ShrdPtr temp;
        Swap(temp);
    }


    void Swap(ShrdPtr& other) noexcept {
        T* tempData = data_;
        data_ = other.data_;
        other.data_ = tempData;

        ControlBlock* tempBlock = block_;
        block_ = other.block_;
        other.block_ = tempBlock;
    }


    T& operator*() const {
        if (data_ == nullptr) {
            throw NullPointerException(
                "ShrdPtr: разыменование пустого указателя"
            );
        }

        return *data_;
    }


    T* operator->() const {
        if (data_ == nullptr) {
            throw NullPointerException(
                "ShrdPtr: обращение через пустой указатель"
            );
        }

        return data_;
    }


    operator bool() const noexcept {
        return data_ != nullptr;
    }
};



template <typename T>
class ShrdPtr<T[]> {
private:
    template <typename U>
    friend class ShrdPtr;

    template <typename U>
    friend ShrdPtr<U[]> MakeShrdArray(std::size_t size);


    T* data_;
    ControlBlock* block_;


    static void DeleteArray(void* ptr) {
        delete[] static_cast<T*>(ptr);
    }


    ShrdPtr(T* data)
        : data_(data),
          block_(nullptr) {

        if (data_ == nullptr) {
            return;
        }

        try {
            block_ = new ControlBlock(
                data_,
                &DeleteArray
            );
        }
        catch (...) {
            delete[] data_;
            data_ = nullptr;
            throw;
        }
    }


    void ReleaseCurrent() noexcept {
        if (block_ == nullptr) {
            return;
        }

        ControlBlock* block = block_;

        data_ = nullptr;
        block_ = nullptr;

        --block->strong_;

        if (block->strong_ == 0) {
            void* ptr = block->ptr_;
            void (*deleter)(void*) = block->deleter_;

            bool hasWeakPointers = block->weak_ > 0;

            block->ptr_ = nullptr;

            deleter(ptr);

            if (!hasWeakPointers) {
                delete block;
            }
        }
    }


public:
    ShrdPtr(std::nullptr_t = nullptr) noexcept
        : data_(nullptr),
          block_(nullptr) {}


    ShrdPtr(const ShrdPtr& other) noexcept
        : data_(other.data_),
          block_(other.block_) {

        if (block_ != nullptr) {
            ++block_->strong_;
        }
    }


    ShrdPtr(ShrdPtr&& other) noexcept
        : data_(other.data_),
          block_(other.block_) {

        other.data_ = nullptr;
        other.block_ = nullptr;
    }


    ShrdPtr& operator=(const ShrdPtr& other) noexcept {
        if (this != &other) {
            ShrdPtr temp(other);
            Swap(temp);
        }

        return *this;
    }


    ShrdPtr& operator=(ShrdPtr&& other) noexcept {
        if (this != &other) {
            ShrdPtr temp(std::move(other));
            Swap(temp);
        }

        return *this;
    }


    ~ShrdPtr() noexcept {
        ReleaseCurrent();
    }


    T* Get() const noexcept {
        return data_;
    }


    unsigned int UseCount() const noexcept {
        if (block_ == nullptr) {
            return 0;
        }

        return block_->strong_;
    }


    void Reset() noexcept {
        ShrdPtr temp;
        Swap(temp);
    }


    void Swap(ShrdPtr& other) noexcept {
        T* tempData = data_;
        data_ = other.data_;
        other.data_ = tempData;

        ControlBlock* tempBlock = block_;
        block_ = other.block_;
        other.block_ = tempBlock;
    }


    T& operator[](std::size_t index) const {
        if (data_ == nullptr) {
            throw NullPointerException(
                "ShrdPtr: обращение к пустому массиву"
            );
        }

        return data_[index];
    }


    operator bool() const noexcept {
        return data_ != nullptr;
    }
};



template <typename T, typename... Args>
ShrdPtr<T> MakeShrd(Args&&... args) {
    static_assert(
        !std::is_array_v<T>,
        "Для массива используйте MakeShrdArray"
    );

    return ShrdPtr<T>(
        new T(std::forward<Args>(args)...)
    );
}


template <typename T>
ShrdPtr<T[]> MakeShrdArray(std::size_t size) {
    return ShrdPtr<T[]>(
        new T[size]()
    );
}


#endif