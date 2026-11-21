#include "ShrdPtrTests.h"

#include "../common/TestObjects.h"
#include "../common/TestUtils.h"
#include "../../smrt_ptrs/ShrdPtr.h"
#include "../../smrt_ptrs/UnqPtr.h"

#include <string>
#include <type_traits>
#include <utility>

using namespace TestSupport;

void RunShrdPtrTests() {
    static_assert(!std::is_constructible_v<ShrdPtr<int>, int*>);
    static_assert(!std::is_constructible_v<ShrdPtr<Derived>, const ShrdPtr<Base>&>);

    ShrdPtr<TestObject> empty;

    Check(!empty && empty.UseCount() == 0,
          "Пустой ShrdPtr",
          "пустой, UseCount = 0",
          std::string(PtrText(static_cast<bool>(empty))) +
          ", UseCount = " + std::to_string(empty.UseCount()));

    Throws<NullPointerException>(
        [&] { (void)*empty; },
        "Разыменование пустого ShrdPtr",
        "NullPointerException"
    );

    auto a = MakeShrd<TestObject>(10);

    {
        ShrdPtr<TestObject> b(a);

        Check(a.UseCount() == 2 && a.Get() == b.Get(),
              "Копирование ShrdPtr",
              "UseCount = 2, один объект",
              "UseCount = " + std::to_string(a.UseCount()) +
              ", один объект = " + BoolText(a.Get() == b.Get()));

        b->value = 17;

        Check(a->value == 17,
              "Общий объект",
              "value = 17",
              "value = " + std::to_string(a->value));

        ShrdPtr<TestObject> c(std::move(b));

        Check(!b && c.UseCount() == 2,
              "Перемещение ShrdPtr",
              "b пустой, UseCount = 2",
              std::string("b = ") + PtrText(static_cast<bool>(b)) +
              ", UseCount = " + std::to_string(c.UseCount()));

        c.Reset();

        Check(a.UseCount() == 1,
              "Reset одного владельца",
              "UseCount = 1",
              "UseCount = " + std::to_string(a.UseCount()));

        b = a;
        b = b;

        Check(b.UseCount() == 2 && b->value == 17,
              "Присваивание и самоприсваивание",
              "UseCount = 2, value = 17",
              "UseCount = " + std::to_string(b.UseCount()) +
              ", value = " + std::to_string(b->value));
    }

    Check(a.UseCount() == 1 && TestObject::alive == 1,
          "Остался один владелец",
          "UseCount = 1, alive = 1",
          "UseCount = " + std::to_string(a.UseCount()) +
          ", alive = " + std::to_string(TestObject::alive));

    a.Reset();

    Check(TestObject::alive == 0 && a.UseCount() == 0,
          "Последний владелец удаляет объект",
          "alive = 0, UseCount = 0",
          "alive = " + std::to_string(TestObject::alive) +
          ", UseCount = " + std::to_string(a.UseCount()));

    {
        auto array = MakeShrdArray<TestObject>(3);
        array[0].value = 10;
        array[1].value = 20;
        array[2].value = 30;

        ShrdPtr<TestObject[]> copy(array);

        Check(array.UseCount() == 2 &&
              TestObject::alive == 3 &&
              copy[0].value == 10 &&
              copy[2].value == 30,
              "ShrdPtr<T[]>: создание и копирование",
              "UseCount = 2, alive = 3, значения = 10 и 30",
              "UseCount = " + std::to_string(array.UseCount()) +
              ", alive = " + std::to_string(TestObject::alive) +
              ", значения = " + std::to_string(copy[0].value) +
              " и " + std::to_string(copy[2].value));

        array.Reset();

        Check(copy.UseCount() == 1 && TestObject::alive == 3,
              "ShrdPtr<T[]>: Reset одного владельца",
              "UseCount = 1, alive = 3",
              "UseCount = " + std::to_string(copy.UseCount()) +
              ", alive = " + std::to_string(TestObject::alive));

        copy.Reset();

        Check(TestObject::alive == 0,
              "ShrdPtr<T[]>: delete[] последним владельцем",
              "alive = 0",
              "alive = " + std::to_string(TestObject::alive));
    }
}

void RunInheritanceTests() {
    {
        auto child = MakeUnq<Derived>();
        UnqPtr<Base> base(std::move(child));

        Check(!child && base->Value() == 2,
              "UnqPtr Derived -> Base",
              "child пустой, Value = 2",
              std::string("child = ") + PtrText(static_cast<bool>(child)) +
              ", Value = " + std::to_string(base->Value()));
    }

    {
        auto child = MakeShrd<Derived>();
        ShrdPtr<Base> base(child);
        ShrdPtr<Base> moved(std::move(child));

        Check(!child && base.UseCount() == 2 && moved->Value() == 2,
              "ShrdPtr Derived -> Base",
              "child пустой, UseCount = 2, Value = 2",
              std::string("child = ") + PtrText(static_cast<bool>(child)) +
              ", UseCount = " + std::to_string(base.UseCount()) +
              ", Value = " + std::to_string(moved->Value()));
    }

    {
        auto child = MakeShrd<NonVirtualDerived>();
        ShrdPtr<NonVirtualBase> base(child);
        child.Reset();

        Check(NonVirtualDerived::alive == 1 && base.UseCount() == 1,
              "ControlBlock хранит deleter исходного типа",
              "alive = 1, UseCount = 1",
              "alive = " + std::to_string(NonVirtualDerived::alive) +
              ", UseCount = " + std::to_string(base.UseCount()));

        base.Reset();

        Check(NonVirtualDerived::alive == 0,
              "deleter удаляет Derived даже через ShrdPtr<Base>",
              "alive = 0",
              "alive = " + std::to_string(NonVirtualDerived::alive));
    }
}
