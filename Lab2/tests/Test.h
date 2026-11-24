#pragma once

#include <exception>
#include <initializer_list>
#include <iostream>
#include <stdexcept>
#include <string>

#define CHECK(...) do { if (!(__VA_ARGS__)) \
    throw std::runtime_error(std::string(__FILE__) + ":" + std::to_string(__LINE__) + \
                             ": " + #__VA_ARGS__); } while (false)

template <class Exception, class Function>
void Throws(Function&& function) {
    try {
        function();
    } catch (const Exception&) {
        return;
    }
    throw std::runtime_error("Ожидаемое исключение не выброшено");
}

struct Test {
    const char* name;
    void (*run)();
};

inline int Run(std::initializer_list<Test> tests) {
    std::size_t passed = 0;
    for (const auto& test : tests) {
        try {
            test.run();
            ++passed;
        } catch (const std::exception& error) {
            std::cerr << test.name << ": " << error.what() << '\n';
        } catch (...) {
            std::cerr << test.name << ": неизвестное исключение\n";
        }
    }
    std::cout << passed << '/' << tests.size() << " сценариев пройдено\n";
    return passed == tests.size() ? 0 : 1;
}
