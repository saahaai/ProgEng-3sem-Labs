#ifndef PROGRAMENGENIRING_MSPTR_H
#define PROGRAMENGENIRING_MSPTR_H

#include "../errs/exceptions.h"
#include "../sequence/DynamicArray.h"
#include "../smrt_ptrs/ShrdPtr.h"


template <typename T>
class MemorySpan;


template <typename T>
class MsPtr {
private:
    friend class MemorySpan<T>;

    ShrdPtr<DynamicArray<ShrdPtr<T>>> items_;
    int index_;


    MsPtr(
        const ShrdPtr<DynamicArray<ShrdPtr<T>>>& items,
        int index
    )
        : items_(items),
          index_(index) {}


    void CheckValid() const {
        if (!items_) {
            throw NullPointerException(
                "MsPtr: пустой указатель"
            );
        }

        if (index_ < 0 || index_ >= items_->GetSize()) {
            throw IndexOutOfRangeException(
                "MsPtr: выход за границы массива"
            );
        }
    }


    void Shift(long long offset) {
        CheckValid();

        long long newIndex =
            static_cast<long long>(index_) + offset;

        if (
            newIndex < 0 ||
            newIndex >= items_->GetSize()
        ) {
            throw IndexOutOfRangeException(
                "MsPtr: выход за границы массива"
            );
        }

        index_ = static_cast<int>(newIndex);
    }


public:
    MsPtr() noexcept
        : items_(),
          index_(0) {}


    MsPtr(const MsPtr&) = default;
    MsPtr(MsPtr&&) noexcept = default;

    MsPtr& operator=(const MsPtr&) = default;
    MsPtr& operator=(MsPtr&&) noexcept = default;

    ~MsPtr() = default;


    T& operator*() const {
        CheckValid();

        return *items_->Get(index_);
    }


    T& operator[](int offset) const {
        return *(*this + offset);
    }


    MsPtr& operator+=(int offset) {
        Shift(offset);
        return *this;
    }


    MsPtr& operator-=(int offset) {
        Shift(-static_cast<long long>(offset));
        return *this;
    }


    MsPtr operator+(int offset) const {
        MsPtr result(*this);
        result += offset;

        return result;
    }


    MsPtr operator-(int offset) const {
        MsPtr result(*this);
        result -= offset;

        return result;
    }


    int operator-(const MsPtr& other) const {
        CheckValid();
        other.CheckValid();

        if (items_.Get() != other.items_.Get()) {
            throw InvalidArgumentException(
                "MsPtr: указатели относятся к разным массивам"
            );
        }

        return index_ - other.index_;
    }


    MsPtr& operator++() {
        return *this += 1;
    }


    MsPtr operator++(int) {
        MsPtr old(*this);
        ++(*this);

        return old;
    }


    MsPtr& operator--() {
        return *this -= 1;
    }


    MsPtr operator--(int) {
        MsPtr old(*this);
        --(*this);

        return old;
    }


    bool operator==(const MsPtr& other) const noexcept {
        return items_.Get() == other.items_.Get()
            && index_ == other.index_;
    }


    bool operator!=(const MsPtr& other) const noexcept {
        return !(*this == other);
    }


    bool operator<(const MsPtr& other) const noexcept {
        if (items_.Get() != other.items_.Get()) {
            return false;
        }

        return index_ < other.index_;
    }


    bool operator>(const MsPtr& other) const noexcept {
        if (items_.Get() != other.items_.Get()) {
            return false;
        }

        return index_ > other.index_;
    }


    bool operator<=(const MsPtr& other) const noexcept {
        if (items_.Get() != other.items_.Get()) {
            return false;
        }

        return index_ <= other.index_;
    }


    bool operator>=(const MsPtr& other) const noexcept {
        if (items_.Get() != other.items_.Get()) {
            return false;
        }

        return index_ >= other.index_;
    }


    int GetIndex() const {
        CheckValid();
        return index_;
    }


    operator bool() const noexcept {
        return static_cast<bool>(items_);
    }
};


#endif