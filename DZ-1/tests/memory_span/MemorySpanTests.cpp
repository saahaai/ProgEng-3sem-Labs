#include "MemorySpanTests.h"

#include "../common/TestObjects.h"
#include "../common/TestUtils.h"
#include "../../memory_span/MemorySpan.h"

#include <string>

using namespace TestSupport;

void RunMemorySpanTests() {
    MemorySpan<int> empty;

    Check(empty.GetLength() == 0,
          "Пустой MemorySpan",
          "length = 0",
          "length = " + std::to_string(empty.GetLength()));

    Throws<InvalidArgumentException>(
        [] { MemorySpan<int> bad(-1); },
        "Отрицательный размер MemorySpan",
        "InvalidArgumentException"
    );

    Throws<NullPointerException>(
        [] { MemorySpan<int> bad(nullptr, 2); },
        "nullptr при ненулевом размере MemorySpan",
        "NullPointerException"
    );

    Throws<IndexOutOfRangeException>(
        [&] { (void)empty.Get(0); },
        "Get за границей MemorySpan",
        "IndexOutOfRangeException"
    );

    int values[] = {10, 20, 30};
    MemorySpan<int> span(values, 3);

    auto separate = span.Get(0);
    *separate = 99;

    Check(*span.Copy(0) == 10 && *separate == 99,
          "Get создаёт независимую копию",
          "в span = 10, копия = 99",
          "в span = " + std::to_string(*span.Copy(0)) +
          ", копия = " + std::to_string(*separate));

    auto shared = span.Copy(0);
    *shared = 17;

    Check(*span.Get(0) == 17 && shared.UseCount() == 2,
          "Copy разделяет элемент",
          "значение = 17, UseCount = 2",
          "значение = " + std::to_string(*span.Get(0)) +
          ", UseCount = " + std::to_string(shared.UseCount()));

    shared.Reset();

    MemorySpan<int> copy(span);
    MemorySpan<int> assigned;
    assigned = copy;

    Check(assigned.Locate(0) == span.Locate(0),
          "Копии MemorySpan разделяют массив",
          "Locate(0) равны",
          std::string("равны = ") +
          BoolText(assigned.Locate(0) == span.Locate(0)));

    MsPtr<TestObject> survivor;
    ShrdPtr<TestObject> element;

    {
        MemorySpan<TestObject> objects(3);
        survivor = objects.Locate(1);
        element = objects.Copy(2);
    }

    Check(TestObject::alive == 3,
          "MsPtr сохраняет данные после уничтожения оболочки MemorySpan",
          "alive = 3",
          "alive = " + std::to_string(TestObject::alive));

    survivor = MsPtr<TestObject>();

    Check(TestObject::alive == 1,
          "Освобождение MsPtr освобождает массив кроме отдельного Copy",
          "alive = 1",
          "alive = " + std::to_string(TestObject::alive));

    element.Reset();
}
