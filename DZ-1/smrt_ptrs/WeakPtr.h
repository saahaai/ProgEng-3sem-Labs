#ifndef PROGRAMENGENIRING_WEAKPTR_H
#define PROGRAMENGENIRING_WEAKPTR_H

#include "ShrdPtr.h"

#include <type_traits>
#include <utility>


template <typename T>
class WeakPtr {
private:
    template <typename U>
    friend class WeakPtr;


    T* data_;
    ControlBlock* block_;


    void AddWeakReference() noexcept {
        if (block_ != nullptr) {
            ++block_->weak_;
        }
    }


    void ReleaseCurrent() noexcept {
        if (block_ == nullptr) {
            return;
        }

        ControlBlock* block = block_;

        data_ = nullptr;
        block_ = nullptr;

        --block->weak_;

        if (block->weak_ == 0 &&
            block->strong_ == 0) {

            delete block;
        }
    }


public:
    WeakPtr() noexcept
        : data_(nullptr),
          block_(nullptr) {}


    WeakPtr(const ShrdPtr<T>& shared) noexcept
        : data_(shared.data_),
          block_(shared.block_) {

        AddWeakReference();
    }


    template <
        typename U,
        typename = std::enable_if_t<
            std::is_convertible_v<U*, T*>
        >
    >
    WeakPtr(const ShrdPtr<U>& shared) noexcept
        : data_(shared.data_),
          block_(shared.block_) {

        AddWeakReference();
    }


    WeakPtr(const WeakPtr& other) noexcept
        : data_(other.data_),
          block_(other.block_) {

        AddWeakReference();
    }


    template <
        typename U,
        typename = std::enable_if_t<
            std::is_convertible_v<U*, T*>
        >
    >
    WeakPtr(const WeakPtr<U>& other) noexcept
        : data_(other.data_),
          block_(other.block_) {

        AddWeakReference();
    }


    WeakPtr(WeakPtr&& other) noexcept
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
    WeakPtr(WeakPtr<U>&& other) noexcept
        : data_(other.data_),
          block_(other.block_) {

        other.data_ = nullptr;
        other.block_ = nullptr;
    }


    WeakPtr& operator=(const WeakPtr& other) noexcept {
        if (this != &other) {
            WeakPtr temp(other);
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
    WeakPtr& operator=(const WeakPtr<U>& other) noexcept {
        WeakPtr temp(other);
        Swap(temp);

        return *this;
    }


    WeakPtr& operator=(WeakPtr&& other) noexcept {
        if (this != &other) {
            WeakPtr temp(std::move(other));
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
    WeakPtr& operator=(WeakPtr<U>&& other) noexcept {
        WeakPtr temp(std::move(other));
        Swap(temp);

        return *this;
    }


    WeakPtr& operator=(const ShrdPtr<T>& shared) noexcept {
        WeakPtr temp(shared);
        Swap(temp);

        return *this;
    }


    template <
        typename U,
        typename = std::enable_if_t<
            std::is_convertible_v<U*, T*>
        >
    >
    WeakPtr& operator=(const ShrdPtr<U>& shared) noexcept {
        WeakPtr temp(shared);
        Swap(temp);

        return *this;
    }


    ~WeakPtr() noexcept {
        ReleaseCurrent();
    }


    unsigned int UseCount() const noexcept {
        if (block_ == nullptr) {
            return 0;
        }

        return block_->strong_;
    }


    bool Expired() const noexcept {
        return block_ == nullptr ||
               block_->strong_ == 0;
    }


    ShrdPtr<T> Lock() const noexcept {
        if (Expired()) {
            return ShrdPtr<T>();
        }

        return ShrdPtr<T>(
            data_,
            block_
        );
    }


    void Reset() noexcept {
        WeakPtr temp;
        Swap(temp);
    }


    void Swap(WeakPtr& other) noexcept {
        T* tempData = data_;
        data_ = other.data_;
        other.data_ = tempData;

        ControlBlock* tempBlock = block_;
        block_ = other.block_;
        other.block_ = tempBlock;
    }
};


#endif