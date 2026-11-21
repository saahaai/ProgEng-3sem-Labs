#ifndef PROGRAMENGENIRING_TESTUTILS_H
#define PROGRAMENGENIRING_TESTUTILS_H

#include "../../errs/exceptions.h"

#include <exception>
#include <iostream>
#include <string>
#include <vector>

namespace TestSupport {

struct TestError {
    std::string group;
    std::string name;
    std::string expected;
    std::string actual;
    std::string explanation;
};

inline int totalTests = 0;
inline int completedTests = 0;
inline std::string currentGroup;
inline std::vector<TestError> errors;

inline const char* BoolText(bool value) {
    return value ? "true" : "false";
}

inline const char* PtrText(bool value) {
    return value ? "не пустой" : "пустой";
}

inline void ResetResults() {
    totalTests = 0;
    completedTests = 0;
    currentGroup.clear();
    errors.clear();
}

inline void BeginGroup(const std::string& group, int plannedTests) {
    currentGroup = group;
    totalTests += plannedTests;
}

inline void AddError(
    const std::string& name,
    const std::string& expected,
    const std::string& actual,
    const std::string& explanation
) {
    errors.push_back({
        currentGroup,
        name,
        expected,
        actual,
        explanation
    });
}

inline void Check(
    bool condition,
    const std::string& name,
    const std::string& expected,
    const std::string& actual,
    const std::string& explanation = "Проверка получила результат, отличающийся от ожидаемого."
) {
    ++completedTests;

    if (!condition) {
        AddError(name, expected, actual, explanation);
        std::cout << "  [НЕ ПРОЙДЕН] " << name
                  << " | подробности будут показаны в конце\n";
        return;
    }

    std::cout << "  [OK] " << name
              << " | ожидалось: " << expected
              << " | получено: " << actual << '\n';
}

template <typename Exception, typename Function>
void Throws(
    Function function,
    const std::string& name,
    const std::string& expectedException
) {
    ++completedTests;

    try {
        function();
    }
    catch (const Exception& error) {
        std::cout << "  [OK] " << name
                  << " | ожидалось: " << expectedException
                  << " | получено: " << expectedException
                  << " (" << error.what() << ")\n";
        return;
    }
    catch (const std::exception& error) {
        AddError(
            name,
            expectedException,
            std::string("другое исключение: ") + error.what(),
            "Операция выбросила исключение, но не того типа, который ожидался в тесте."
        );

        std::cout << "  [НЕ ПРОЙДЕН] " << name
                  << " | подробности будут показаны в конце\n";
        return;
    }
    catch (...) {
        AddError(
            name,
            expectedException,
            "неизвестное исключение",
            "Операция выбросила неизвестное исключение вместо ожидаемого типа."
        );

        std::cout << "  [НЕ ПРОЙДЕН] " << name
                  << " | подробности будут показаны в конце\n";
        return;
    }

    AddError(
        name,
        expectedException,
        "исключение не выброшено",
        "Операция должна была сообщить об ошибке исключением, но завершилась без него."
    );

    std::cout << "  [НЕ ПРОЙДЕН] " << name
              << " | подробности будут показаны в конце\n";
}

inline void AddUnexpectedGroupError(const std::string& message) {
    AddError(
        "Необработанное исключение в группе",
        "группа выполняется до конца без неожиданного исключения",
        message,
        "Исключение возникло вне Check/Throws, поэтому оставшиеся проверки этой группы выполнить безопасно нельзя. Остальные группы продолжат работу."
    );
}

inline int ErrorCount() {
    return static_cast<int>(errors.size());
}

inline void PrintErrors() {
    if (errors.empty()) {
        return;
    }

    std::cout << "\n========== ПОДРОБНОЕ ОПИСАНИЕ ОШИБОК ==========\n";

    for (std::size_t i = 0; i < errors.size(); ++i) {
        const TestError& error = errors[i];

        std::cout
            << "\nОшибка " << (i + 1) << '\n'
            << "  Группа:      " << error.group << '\n'
            << "  Тест:        " << error.name << '\n'
            << "  Что значит:  " << error.explanation << '\n'
            << "  Ожидалось:   " << error.expected << '\n'
            << "  Получено:    " << error.actual << '\n';
    }
}

} // namespace TestSupport

#endif
