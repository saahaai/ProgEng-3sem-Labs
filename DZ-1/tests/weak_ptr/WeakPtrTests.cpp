#include "WeakPtrTests.h"

#include "../common/TestObjects.h"
#include "../common/TestUtils.h"
#include "../../smrt_ptrs/ShrdPtr.h"
#include "../../smrt_ptrs/WeakPtr.h"

#include <string>
#include <type_traits>
#include <utility>

using namespace TestSupport;

void RunWeakPtrTests() {
    static_assert(!std::is_constructible_v<WeakPtr<Derived>, const WeakPtr<Base>&>);

    {
        WeakPtr<TestObject> weak;
        auto locked = weak.Lock();

        Check(weak.Expired() && weak.UseCount() == 0 && !locked,
              "Пустой WeakPtr",
              "Expired = true, UseCount = 0, Lock пустой",
              std::string("Expired = ") + BoolText(weak.Expired()) +
              ", UseCount = " + std::to_string(weak.UseCount()) +
              ", Lock = " + PtrText(static_cast<bool>(locked)));
    }

    {
        auto shared = MakeShrd<TestObject>(25);
        WeakPtr<TestObject> weak(shared);

        unsigned int before = shared.UseCount();
        auto locked = weak.Lock();
        unsigned int after = shared.UseCount();

        Check(before == 1 && after == 2 && locked.Get() == shared.Get(),
              "WeakPtr не владеет объектом, Lock создаёт владельца",
              "до Lock = 1, после = 2, тот же объект",
              "до = " + std::to_string(before) +
              ", после = " + std::to_string(after) +
              ", тот же объект = " + BoolText(locked.Get() == shared.Get()));
    }

    {
        auto shared = MakeShrd<TestObject>(30);
        WeakPtr<TestObject> first(shared);
        WeakPtr<TestObject> copy(first);
        WeakPtr<TestObject> moved(std::move(copy));
        WeakPtr<TestObject> assigned;
        assigned = first;

        Check(shared.UseCount() == 1 &&
              copy.Expired() &&
              !moved.Expired() &&
              !assigned.Expired(),
              "Копирование и перемещение WeakPtr",
              "UseCount владельцев = 1, moved-from истёк, остальные живы",
              "UseCount = " + std::to_string(shared.UseCount()) +
              ", moved-from Expired = " + BoolText(copy.Expired()));

        moved.Reset();
        assigned.Reset();

        Check(!first.Expired() && shared.UseCount() == 1,
              "Reset WeakPtr",
              "основной WeakPtr жив, UseCount = 1",
              std::string("Expired = ") + BoolText(first.Expired()) +
              ", UseCount = " + std::to_string(shared.UseCount()));
    }

    {
        int before = TestObject::alive;
        WeakPtr<TestObject> weak;

        {
            auto shared = MakeShrd<TestObject>(50);
            weak = shared;
        }

        auto locked = weak.Lock();

        Check(TestObject::alive == before &&
              weak.Expired() &&
              weak.UseCount() == 0 &&
              !locked,
              "WeakPtr после удаления последнего ShrdPtr",
              "объект удалён, Expired = true, UseCount = 0, Lock пустой",
              "alive = " + std::to_string(TestObject::alive) +
              ", Expired = " + BoolText(weak.Expired()) +
              ", UseCount = " + std::to_string(weak.UseCount()) +
              ", Lock = " + PtrText(static_cast<bool>(locked)));
    }

    {
        WeakPtr<Base> weakBase;

        {
            auto child = MakeShrd<Derived>();
            weakBase = child;
            auto locked = weakBase.Lock();

            Check(locked && locked->Value() == 2 && child.UseCount() == 2,
                  "WeakPtr Derived -> Base",
                  "Value = 2, UseCount = 2",
                  "Value = " + std::to_string(locked->Value()) +
                  ", UseCount = " + std::to_string(child.UseCount()));
        }

        Check(weakBase.Expired() && Derived::alive == 0,
              "Истечение WeakPtr<Base>",
              "Expired = true, Derived::alive = 0",
              std::string("Expired = ") + BoolText(weakBase.Expired()) +
              ", Derived::alive = " + std::to_string(Derived::alive));
    }
}

void RunSharedCycleProblemTest() {
    WeakPtr<SharedCycleNode> firstObserver;
    WeakPtr<SharedCycleNode> secondObserver;

    {
        auto first = MakeShrd<SharedCycleNode>();
        auto second = MakeShrd<SharedCycleNode>();

        first->next = second;
        second->next = first;

        firstObserver = first;
        secondObserver = second;
    }

    Check(
        SharedCycleNode::alive == 0,
        "Цикл из двух ShrdPtr должен показать проблему владения",
        "после выхода из области alive = 0",
        "alive = " + std::to_string(SharedCycleNode::alive),
        "Два объекта владеют друг другом через ShrdPtr. После уничтожения внешних ShrdPtr у каждого остаётся strong-ссылка из второго объекта, поэтому счётчик не достигает нуля и объекты сами не удаляются."
    );

    auto first = firstObserver.Lock();
    auto second = secondObserver.Lock();

    if (first) {
        first->next.Reset();
    }

    if (second) {
        second->next.Reset();
    }

    first.Reset();
    second.Reset();
    firstObserver.Reset();
    secondObserver.Reset();
}

void RunWeakCycleSolutionTest() {
    {
        auto first = MakeShrd<WeakNode>();
        auto second = MakeShrd<WeakNode>();

        first->next = second;
        second->previous = first;

        Check(WeakNode::alive == 2 &&
              first.UseCount() == 1 &&
              second.UseCount() == 2,
              "Циклическая структура с WeakPtr",
              "alive = 2, strong counts = 1 и 2",
              "alive = " + std::to_string(WeakNode::alive) +
              ", strong counts = " + std::to_string(first.UseCount()) +
              " и " + std::to_string(second.UseCount()),
              "WeakPtr previous наблюдает за first, но не увеличивает его strong-счётчик. Поэтому настоящего цикла владения нет."
        );
    }

    Check(
        WeakNode::alive == 0,
        "WeakPtr разрывает цикл владения",
        "после выхода из области alive = 0",
        "alive = " + std::to_string(WeakNode::alive),
        "После уничтожения внешних ShrdPtr strong-счётчики доходят до нуля, потому что WeakPtr не владеет объектом. Оба узла корректно удаляются."
    );
}
