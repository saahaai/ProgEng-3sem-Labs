#include "ExceptionSafetyTests.h"

#include "../common/TestObjects.h"
#include "../common/TestUtils.h"
#include "../../memory_span/MemorySpan.h"
#include "../../sequence/DynamicArray.h"

#include <string>

using namespace TestSupport;

void RunExceptionSafetyTests() {
    ThrowingObject::budget = 1;

    Throws<InvalidArgumentException>(
        [] { MemorySpan<ThrowingObject> bad(3); },
        "Исключение при создании MemorySpan",
        "InvalidArgumentException"
    );

    Check(ThrowingObject::alive == 0,
          "Очистка незавершённого MemorySpan",
          "alive = 0",
          "alive = " + std::to_string(ThrowingObject::alive));

    ThrowingObject::budget = -1;

    {
        ThrowingObject value;
        ThrowingObject::budget = 4;

        Throws<InvalidArgumentException>(
            [&] { DynamicArray<ThrowingObject> bad(4, value); },
            "Исключение при заполнении DynamicArray",
            "InvalidArgumentException"
        );

        Check(ThrowingObject::alive == 1,
              "Очистка незавершённого DynamicArray",
              "alive = 1",
              "alive = " + std::to_string(ThrowingObject::alive));

        ThrowingObject::budget = -1;
    }

    Check(ThrowingObject::alive == 0,
          "Финальная очистка ThrowingObject",
          "alive = 0",
          "alive = " + std::to_string(ThrowingObject::alive));
}
