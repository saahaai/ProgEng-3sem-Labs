#include "UnqPtrTests.h"

#include "../common/TestObjects.h"
#include "../common/TestUtils.h"
#include "../../smrt_ptrs/UnqPtr.h"

#include <string>
#include <type_traits>
#include <utility>

using namespace TestSupport;

void RunUnqPtrTests() {
    static_assert(!std::is_copy_constructible_v<UnqPtr<int>>);
    static_assert(!std::is_copy_assignable_v<UnqPtr<int>>);
    static_assert(std::is_nothrow_move_constructible_v<UnqPtr<int>>);
    static_assert(!std::is_constructible_v<UnqPtr<int>, int*>);
    static_assert(!std::is_constructible_v<UnqPtr<Derived>, UnqPtr<Base>&&>);

    UnqPtr<TestObject> empty;

    Check(!empty,
          "Пустой UnqPtr",
          "пустой",
          PtrText(static_cast<bool>(empty)));

    Throws<NullPointerException>(
        [&] { (void)*empty; },
        "Разыменование пустого UnqPtr",
        "NullPointerException"
    );

    auto a = MakeUnq<TestObject>(10);

    Check(a && a->value == 10 && TestObject::alive == 1,
          "MakeUnq создаёт объект",
          "value = 10, alive = 1",
          "value = " + std::to_string(a->value) +
          ", alive = " + std::to_string(TestObject::alive));

    UnqPtr<TestObject> b(std::move(a));

    Check(!a && b && b->value == 10,
          "Конструктор перемещения",
          "старый пустой, новый value = 10",
          std::string("старый = ") + PtrText(static_cast<bool>(a)) +
          ", новый value = " + std::to_string(b->value));

    TestObject* raw = b.Release();

    Check(!b && raw != nullptr && raw->value == 10,
          "Release",
          "UnqPtr пустой, raw value = 10",
          std::string("UnqPtr = ") + PtrText(static_cast<bool>(b)) +
          ", raw value = " + std::to_string(raw ? raw->value : -1));

    delete raw;

    auto array = MakeUnqArray<int>(3);
    array[0] = 10;
    array[1] = 20;
    array[2] = 30;

    Check(array[0] == 10 && array[1] == 20 && array[2] == 30,
          "UnqPtr<T[]> и operator[]",
          "10, 20, 30",
          std::to_string(array[0]) + ", " +
          std::to_string(array[1]) + ", " +
          std::to_string(array[2]));

    UnqPtr<int[]> movedArray(std::move(array));

    Check(!array && movedArray[1] == 20,
          "Перемещение UnqPtr<T[]>",
          "старый пустой, новый[1] = 20",
          std::string("старый = ") + PtrText(static_cast<bool>(array)) +
          ", новый[1] = " + std::to_string(movedArray[1]));

    movedArray.Reset();

    Throws<NullPointerException>(
        [&] { (void)movedArray[0]; },
        "Доступ к пустому UnqPtr<T[]>",
        "NullPointerException"
    );

    Check(TestObject::alive == 0,
          "Очистка UnqPtr",
          "alive = 0",
          "alive = " + std::to_string(TestObject::alive));
}
