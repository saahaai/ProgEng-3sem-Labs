#ifndef PROGRAMENGENIRING_MEMORYSPAN_H
#define PROGRAMENGENIRING_MEMORYSPAN_H

#include "MsPtr.h"

#include "../sequence/DynamicArray.h"
#include "../smrt_ptrs/ShrdPtr.h"
#include "../smrt_ptrs/UnqPtr.h"


template <typename T>
class MemorySpan {
private:
    ShrdPtr<DynamicArray<ShrdPtr<T>>> items_;


    void CheckIndex(int index) const {
        if (index < 0 || index >= GetLength()) {
            throw IndexOutOfRangeException(
                "MemorySpan: выход за границы массива"
            );
        }
    }


public:
    MemorySpan(int size = 0)
        : items_() {

        if (size < 0) {
            throw InvalidArgumentException(
                "MemorySpan: отрицательный размер"
            );
        }

        if (size == 0) {
            return;
        }

        items_ =
            MakeShrd<DynamicArray<ShrdPtr<T>>>(size);

        for (int i = 0; i < size; ++i) {
            items_->Set(
                i,
                MakeShrd<T>()
            );
        }
    }


    MemorySpan(
        const T* items,
        int size
    )
        : items_() {

        if (size < 0) {
            throw InvalidArgumentException(
                "MemorySpan: отрицательный размер"
            );
        }

        if (items == nullptr && size > 0) {
            throw NullPointerException(
                "MemorySpan: передан nullptr при ненулевом размере"
            );
        }

        if (size == 0) {
            return;
        }

        items_ =
            MakeShrd<DynamicArray<ShrdPtr<T>>>(size);

        for (int i = 0; i < size; ++i) {
            items_->Set(
                i,
                MakeShrd<T>(items[i])
            );
        }
    }


    MemorySpan(const MemorySpan&) = default;
    MemorySpan& operator=(const MemorySpan&) = default;

    MemorySpan(MemorySpan&&) noexcept = default;
    MemorySpan& operator=(MemorySpan&&) noexcept = default;

    ~MemorySpan() = default;


    int GetLength() const noexcept {
        if (!items_) {
            return 0;
        }

        return items_->GetSize();
    }


    UnqPtr<T> Get(int index) const {
        CheckIndex(index);

        return MakeUnq<T>(
            *items_->Get(index)
        );
    }


    ShrdPtr<T> Copy(int index) const {
        CheckIndex(index);

        return items_->Get(index);
    }


    MsPtr<T> Locate(int index) const {
        CheckIndex(index);

        return MsPtr<T>(
            items_,
            index
        );
    }
};


#endif