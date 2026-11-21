#ifndef PROGRAMENGENIRING_TESTOBJECTS_H
#define PROGRAMENGENIRING_TESTOBJECTS_H

#include "../../smrt_ptrs/ShrdPtr.h"
#include "../../smrt_ptrs/WeakPtr.h"

struct TestObject {
    inline static int alive = 0;
    int value;

    TestObject(int value = 0)
        : value(value) {
        ++alive;
    }

    TestObject(const TestObject& other)
        : value(other.value) {
        ++alive;
    }

    TestObject& operator=(const TestObject&) = default;

    ~TestObject() {
        --alive;
    }
};

struct ThrowingObject {
    inline static int alive = 0;
    inline static int budget = -1;
    int value = 0;

    static void Tick() {
        if (budget == 0) {
            throw InvalidArgumentException("Тестовое исключение");
        }

        if (budget > 0) {
            --budget;
        }
    }

    ThrowingObject() {
        Tick();
        ++alive;
    }

    ThrowingObject(const ThrowingObject& other)
        : value(other.value) {
        Tick();
        ++alive;
    }

    ThrowingObject& operator=(const ThrowingObject& other) {
        Tick();
        value = other.value;
        return *this;
    }

    ~ThrowingObject() {
        --alive;
    }
};

struct Base {
    virtual ~Base() = default;

    virtual int Value() const {
        return 1;
    }
};

struct Derived : Base {
    inline static int alive = 0;

    Derived() {
        ++alive;
    }

    ~Derived() override {
        --alive;
    }

    int Value() const override {
        return 2;
    }
};

struct NonVirtualBase {
    ~NonVirtualBase() = default;
};

struct NonVirtualDerived : NonVirtualBase {
    inline static int alive = 0;

    NonVirtualDerived() {
        ++alive;
    }

    ~NonVirtualDerived() {
        --alive;
    }
};

struct SharedCycleNode {
    inline static int alive = 0;

    ShrdPtr<SharedCycleNode> next;

    SharedCycleNode() {
        ++alive;
    }

    ~SharedCycleNode() {
        --alive;
    }
};

struct WeakNode {
    inline static int alive = 0;

    ShrdPtr<WeakNode> next;
    WeakPtr<WeakNode> previous;

    WeakNode() {
        ++alive;
    }

    ~WeakNode() {
        --alive;
    }
};

#endif
