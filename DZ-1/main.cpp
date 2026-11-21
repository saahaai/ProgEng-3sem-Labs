#include "tests/Tests.h"
#include "benchmark/Benchmark.h"

#include <iostream>
#include <limits>
#include <string>
#include <thread>

void RunAddressSanitizerDemo() {
    std::cout << "\n=== Проверка AddressSanitizer ===\n";

    int* pointer = new int(42);

    std::cout << "До delete: " << *pointer << '\n';

    delete pointer;

    std::cout << "После delete: " << *pointer << '\n';

}


void RunUndefinedBehaviorSanitizerDemo() {
    std::cout << "\n=== Проверка UndefinedBehaviorSanitizer ===\n";

    volatile int value = std::numeric_limits<int>::max();

    std::cout << "INT_MAX + 1 = " << value + 1 << '\n';

}


int main(int argc, char* argv[]) {
    if (argc == 2) {
        std::string argument = argv[1];

        if (argument == "--tests") {
            return RunAllTests();
        }

        if (argument == "--asan") {
            RunAddressSanitizerDemo();
            return 0;
        }

        if (argument == "--ubsan") {
            RunUndefinedBehaviorSanitizerDemo();
            return 0;
        }

        std::cout << "Неизвестный аргумент: " << argument << '\n';
        std::cout << "Доступные аргументы:\n";
        std::cout << "  --tests\n";
        std::cout << "  --asan\n";
        std::cout << "  --ubsan\n";

        return 1;
    }


    if (argc != 1) {
        std::cout << "Неверное количество аргументов.\n";
        return 1;
    }


    while (true) {
        std::cout
            << "\n========== МЕНЮ ==========\n"
            << "1. Запустить тесты\n"
            << "2. Бенчмарк: маленькие данные\n"
            << "3. Бенчмарк: большие данные\n"
            << "0. Выход\n"
            << "Выбор: ";

        int choice;

        if (!(std::cin >> choice)) {
            if (std::cin.eof()) {
                return 0;
            }

            std::cin.clear();
            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(),
                '\n'
            );

            std::cout << "Введите номер пункта.\n";
            continue;
        }


        try {
            switch (choice) {
                case 0:
                    return 0;

                case 1:
                    RunAllTests();
                    break;

                case 2:
                    RunBenchmarks(false);
                    break;

                case 3:
                    RunBenchmarks(true);
                    break;

                default:
                    std::cout << "Нет такого пункта.\n";
            }
        }
        catch (const std::exception& error) {
            std::cout << "Ошибка: " << error.what() << '\n';
        }
    }
}