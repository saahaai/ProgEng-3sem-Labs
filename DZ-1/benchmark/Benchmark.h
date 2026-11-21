#ifndef PROGRAMENGENIRING_BENCHMARK_H
#define PROGRAMENGENIRING_BENCHMARK_H

#include "../smrt_ptrs/ControlBlock.h"
#include "../smrt_ptrs/ShrdPtr.h"
#include "../smrt_ptrs/UnqPtr.h"

#include <chrono>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <memory>

namespace Benchmark {

using Clock = std::chrono::steady_clock;

inline double MeasureRaw(int count, int repeats) {
    volatile long long checksum = 0;
    double totalTime = 0.0;

    for (int repeat = 0; repeat < repeats; ++repeat) {
        auto start = Clock::now();

        int** pointers = new int*[count]();

        try {
            for (int i = 0; i < count; ++i) {
                pointers[i] = new int(i);
            }

            for (int i = 0; i < count; ++i) {
                checksum += *pointers[i];
            }

            for (int i = 0; i < count; ++i) {
                delete pointers[i];
            }
        }
        catch (...) {
            for (int i = 0; i < count; ++i) {
                delete pointers[i];
            }

            delete[] pointers;
            throw;
        }

        delete[] pointers;

        auto finish = Clock::now();
        totalTime += std::chrono::duration<double, std::milli>(
            finish - start
        ).count();
    }

    (void)checksum;
    return totalTime / repeats;
}


template <typename Pointer, typename Maker>
double MeasureSmart(int count, int repeats, Maker makePointer) {
    volatile long long checksum = 0;
    double totalTime = 0.0;

    for (int repeat = 0; repeat < repeats; ++repeat) {
        auto start = Clock::now();

        Pointer* pointers = new Pointer[count];

        try {
            for (int i = 0; i < count; ++i) {
                pointers[i] = makePointer(i);
            }

            for (int i = 0; i < count; ++i) {
                checksum += *pointers[i];
            }
        }
        catch (...) {
            delete[] pointers;
            throw;
        }

        delete[] pointers;

        auto finish = Clock::now();
        totalTime += std::chrono::duration<double, std::milli>(
            finish - start
        ).count();
    }

    (void)checksum;
    return totalTime / repeats;
}


inline std::size_t RawMemory(int count) {
    return static_cast<std::size_t>(count) *
           (sizeof(int*) + sizeof(int));
}

inline std::size_t UniqueMemory(int count) {
    return static_cast<std::size_t>(count) *
           (sizeof(UnqPtr<int>) + sizeof(int));
}

inline std::size_t SharedMemory(int count) {
    return static_cast<std::size_t>(count) *
           (sizeof(ShrdPtr<int>) + sizeof(int) + sizeof(ControlBlock));
}

inline double ToKiB(std::size_t bytes) {
    return static_cast<double>(bytes) / 1024.0;
}

inline void PrintRow(
    const char* name,
    double time,
    std::size_t memory,
    std::size_t overheadPerObject
) {
    std::cout << std::left << std::setw(10) << name
              << " | " << std::right << std::setw(10) << time
              << " | " << std::setw(14) << ToKiB(memory)
              << " | " << std::setw(19) << overheadPerObject
              << '\n';
}

inline void PrintStlRow(const char* name, double time) {
    std::cout << std::left << std::setw(16) << name
              << " | " << std::right << std::setw(10) << time
              << '\n';
}

} // namespace Benchmark


inline void RunBenchmarks(bool large) {
    const int count = large ? 1000000 : 1000;
    const int repeats = large ? 3 : 100;

    const double rawTime =
        Benchmark::MeasureRaw(count, repeats);

    const double uniqueTime =
        Benchmark::MeasureSmart<UnqPtr<int>>(
            count,
            repeats,
            [](int value) {
                return MakeUnq<int>(value);
            }
        );

    const double sharedTime =
        Benchmark::MeasureSmart<ShrdPtr<int>>(
            count,
            repeats,
            [](int value) {
                return MakeShrd<int>(value);
            }
        );

    const double stdUniqueTime =
        Benchmark::MeasureSmart<std::unique_ptr<int>>(
            count,
            repeats,
            [](int value) {
                return std::make_unique<int>(value);
            }
        );

    const double stdSharedTime =
        Benchmark::MeasureSmart<std::shared_ptr<int>>(
            count,
            repeats,
            [](int value) {
                return std::make_shared<int>(value);
            }
        );

    const std::size_t rawMemory = Benchmark::RawMemory(count);
    const std::size_t uniqueMemory = Benchmark::UniqueMemory(count);
    const std::size_t sharedMemory = Benchmark::SharedMemory(count);

    auto oldFlags = std::cout.flags();
    auto oldPrecision = std::cout.precision();

    std::cout << "\nБенчмарк: создание + чтение + уничтожение\n";
    std::cout << "Объектов: " << count
              << ", повторов: " << repeats << "\n\n";

    std::cout << std::fixed << std::setprecision(3);

    std::cout
        << "Тип        | Время, мс | Расч. память, KiB | Накл. байт/объект\n"
        << "--------------------------------------------------------------\n";

    Benchmark::PrintRow(
        "int*",
        rawTime,
        rawMemory,
        sizeof(int*)
    );

    Benchmark::PrintRow(
        "UnqPtr",
        uniqueTime,
        uniqueMemory,
        sizeof(UnqPtr<int>)
    );

    Benchmark::PrintRow(
        "ShrdPtr",
        sharedTime,
        sharedMemory,
        sizeof(ShrdPtr<int>) + sizeof(ControlBlock)
    );

    std::cout
        << "\nДополнительное сравнение со STL по времени:\n"
        << "Тип              | Время, мс\n"
        << "-----------------------------\n";

    Benchmark::PrintStlRow("std::unique_ptr", stdUniqueTime);
    Benchmark::PrintStlRow("std::shared_ptr", stdSharedTime);

    std::cout
        << "\nПамять рассчитана по sizeof объектов и наших служебных структур.\n"
        << "Внутренние накладные расходы new не учитываются.\n"
        << "Для std::shared_ptr память не выводится, потому что размер его "
           "control block зависит от реализации стандартной библиотеки.\n";

    std::cout.flags(oldFlags);
    std::cout.precision(oldPrecision);
}

#endif
