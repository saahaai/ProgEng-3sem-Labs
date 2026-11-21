#include "DynamicArrayTests.h"

#include "../common/TestUtils.h"
#include "../../sequence/DynamicArray.h"

#include <string>
#include <utility>

using namespace TestSupport;

void RunDynamicArrayTests() {
    DynamicArray<int> array(2, 7);
    array.Set(0, 3);

    Check(array.GetSize() == 2 && array.Get(0) == 3 && array[1] == 7,
          "Создание, Get, Set, operator[]",
          "size = 2, элементы = 3, 7",
          "size = " + std::to_string(array.GetSize()) +
          ", элементы = " + std::to_string(array.Get(0)) +
          ", " + std::to_string(array[1]));

    array.Resize(4);

    Check(array[0] == 3 && array[1] == 7 && array[2] == 0 && array[3] == 0,
          "Resize с увеличением",
          "3, 7, 0, 0",
          std::to_string(array[0]) + ", " +
          std::to_string(array[1]) + ", " +
          std::to_string(array[2]) + ", " +
          std::to_string(array[3]));

    array.Resize(1);
    array.push_back(9);
    array.pop_back();

    Check(array.GetSize() == 1 && array[0] == 3,
          "Resize, push_back, pop_back",
          "size = 1, первый = 3",
          "size = " + std::to_string(array.GetSize()) +
          ", первый = " + std::to_string(array[0]));

    int data[] = {1, 2, 3};
    DynamicArray<int> original(data, 3);
    DynamicArray<int> copy(original);
    copy.Set(0, 100);

    Check(original[0] == 1 && copy[0] == 100,
          "Копирование DynamicArray",
          "оригинал[0] = 1, копия[0] = 100",
          "оригинал[0] = " + std::to_string(original[0]) +
          ", копия[0] = " + std::to_string(copy[0]));

    DynamicArray<int> moved(std::move(copy));

    Check(copy.GetSize() == 0 && moved.GetSize() == 3 && moved[0] == 100,
          "Перемещение DynamicArray",
          "старый size = 0, новый size = 3, [0] = 100",
          "старый size = " + std::to_string(copy.GetSize()) +
          ", новый size = " + std::to_string(moved.GetSize()) +
          ", [0] = " + std::to_string(moved[0]));

    DynamicArray<int> assigned;
    assigned = original;
    original.Set(1, 200);

    DynamicArray<int> moveAssigned;
    moveAssigned = std::move(assigned);

    Check(original[1] == 200 &&
          moveAssigned[1] == 2 &&
          assigned.GetSize() == 0 &&
          moveAssigned.GetSize() == 3,
          "Операторы присваивания DynamicArray",
          "копии независимы, moved-from size = 0, новый size = 3",
          "original[1] = " + std::to_string(original[1]) +
          ", moved[1] = " + std::to_string(moveAssigned[1]) +
          ", старый size = " + std::to_string(assigned.GetSize()) +
          ", новый size = " + std::to_string(moveAssigned.GetSize()));

    Throws<InvalidArgumentException>(
        [] { DynamicArray<int> bad(-1); },
        "Отрицательный размер",
        "InvalidArgumentException"
    );

    Throws<NullPointerException>(
        [] { DynamicArray<int> bad(nullptr, 2); },
        "nullptr при ненулевом размере",
        "NullPointerException"
    );

    Throws<IndexOutOfRangeException>(
        [&] { (void)array.Get(5); },
        "Get за границей",
        "IndexOutOfRangeException"
    );

    Throws<IndexOutOfRangeException>(
        [&] { array.Set(-1, 5); },
        "Set за границей",
        "IndexOutOfRangeException"
    );

    DynamicArray<int> empty;

    Throws<EmptyContainerException>(
        [&] { empty.pop_back(); },
        "pop_back у пустого массива",
        "EmptyContainerException"
    );
}
