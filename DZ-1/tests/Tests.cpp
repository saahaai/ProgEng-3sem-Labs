#include "Tests.h"

#include "common/TestObjects.h"
#include "common/TestUtils.h"
#include "dynamic_array/DynamicArrayTests.h"
#include "exceptions/ExceptionSafetyTests.h"
#include "memory_span/MemorySpanTests.h"
#include "memory_span/MsPtrTests.h"
#include "shrd_ptr/ShrdPtrTests.h"
#include "unq_ptr/UnqPtrTests.h"
#include "weak_ptr/WeakPtrTests.h"

#include <exception>
#include <iostream>
#include <string>

namespace {

struct TestCase {
    const char* name;
    void (*run)();
    int plannedTests;
};

} // namespace

int RunAllTests() {
    TestCase tests[] = {
        {"UnqPtr", &RunUnqPtrTests, 9},
        {"ShrdPtr", &RunShrdPtrTests, 12},
        {"WeakPtr", &RunWeakPtrTests, 7},

   //     {"Цикл ShrdPtr: демонстрация проблемы", &RunSharedCycleProblemTest, 1},

        {"Цикл ссылок: решение через WeakPtr", &RunWeakCycleSolutionTest, 2},

        {"Подтипизация и deleter", &RunInheritanceTests, 4},
        {"DynamicArray", &RunDynamicArrayTests, 11},
        {"Обработка исключений и очистка", &RunExceptionSafetyTests, 5},
        {"MemorySpan", &RunMemorySpanTests, 9},
        {"MsPtr", &RunMsPtrTests, 14}
    };

    TestSupport::ResetResults();

    const int groupCount = static_cast<int>(sizeof(tests) / sizeof(tests[0]));

    std::cout << "\n========== ЗАПУСК ТЕСТОВ ==========\n";

    for (const auto& test : tests) {
        TestSupport::BeginGroup(test.name, test.plannedTests);

        std::cout << "\n[ГРУППА] " << test.name << '\n';

        try {
            test.run();
        }
        catch (const std::exception& error) {
            TestSupport::AddUnexpectedGroupError(error.what());
            ThrowingObject::budget = -1;
        }
        catch (...) {
            TestSupport::AddUnexpectedGroupError("неизвестное исключение");
            ThrowingObject::budget = -1;
        }
    }

    TestSupport::BeginGroup("Финальная очистка", 1);

    bool cleanupOk =
        TestObject::alive == 0 &&
        ThrowingObject::alive == 0 &&
        Derived::alive == 0 &&
        NonVirtualDerived::alive == 0 &&
        WeakNode::alive == 0 &&
        SharedCycleNode::alive == 0;

    TestSupport::Check(
        cleanupOk,
        "Финальная очистка тестовых объектов",
        "все alive = 0",
        "TestObject=" + std::to_string(TestObject::alive) +
        ", ThrowingObject=" + std::to_string(ThrowingObject::alive) +
        ", Derived=" + std::to_string(Derived::alive) +
        ", NonVirtualDerived=" + std::to_string(NonVirtualDerived::alive) +
        ", WeakNode=" + std::to_string(WeakNode::alive) +
        ", SharedCycleNode=" + std::to_string(SharedCycleNode::alive),
        "После завершения всех активных тестов не должно оставаться живых тестовых объектов."
    );

    std::cout
        << "\n========== ИТОГ ТЕСТИРОВАНИЯ ==========\n"
        << "Выполнено тестов: " << TestSupport::completedTests
        << " из " << TestSupport::totalTests << '\n'
        << "Групп запущено: " << groupCount << '\n'
        << "Ошибок: " << TestSupport::ErrorCount() << '\n';

    TestSupport::PrintErrors();

    if (TestSupport::ErrorCount() == 0) {
        std::cout << "\nВсе тесты пройдены без ошибок.\n";
    }

    return TestSupport::ErrorCount() == 0 ? 0 : 1;
}
