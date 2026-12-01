#ifndef PROGRAMENGENIRING_CONTROLBLOCK_H
#define PROGRAMENGENIRING_CONTROLBLOCK_H


template <typename T>
class ShrdPtr;

template <typename T>
class WeakPtr;


class ControlBlock {
private:
    void* ptr_;

    unsigned int strong_;
    unsigned int weak_;

    void (*deleter_)(void*);


    ControlBlock(void* ptr, void (*deleter)(void*)) noexcept
        : ptr_(ptr),
          strong_(1),
          weak_(1), // Служебная ссылка удерживает блок до завершения deleter_.
          deleter_(deleter) {}

    void ReleaseStrong() noexcept {
        if (--strong_ == 0) {
            void* ptr = ptr_;
            ptr_ = nullptr;
            deleter_(ptr);
            ReleaseWeak();
        }
    }

    void ReleaseWeak() noexcept {
        if (--weak_ == 0) {
            delete this;
        }
    }


    template <typename T>
    friend class ShrdPtr;

    template <typename T>
    friend class WeakPtr;
};


#endif
