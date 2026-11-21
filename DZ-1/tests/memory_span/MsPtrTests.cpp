#include "MsPtrTests.h"

#include "../common/TestUtils.h"
#include "../../memory_span/MemorySpan.h"

#include <string>
#include <utility>

using namespace TestSupport;

void RunMsPtrTests() {
    int data[] = {10, 20, 30, 40};

    MemorySpan<int> span(data, 4);
    MemorySpan<int> other(data, 4);

    auto first = span.Locate(0);
    auto last = span.Locate(3);

    Check(last - first == 3 &&
          first + 3 == last &&
          last - 3 == first,
          "Арифметика MsPtr",
          "разность = 3, смещения корректны",
          "разность = " + std::to_string(last - first) +
          ", first+3==last: " + BoolText(first + 3 == last));

    Check(first[1] == 20 && last[-1] == 30,
          "Индексация MsPtr",
          "20 и 30",
          std::to_string(first[1]) + " и " + std::to_string(last[-1]));

    Check(first < last &&
          last > first &&
          first <= first &&
          last >= first,
          "Сравнения MsPtr одного MemorySpan",
          "все true",
          BoolText(first < last &&
                   last > first &&
                   first <= first &&
                   last >= first));

    auto otherFirst = other.Locate(0);

    Check(!(first < otherFirst) &&
          !(first > otherFirst) &&
          !(first <= otherFirst) &&
          !(first >= otherFirst),
          "Сравнения MsPtr разных MemorySpan",
          "все false",
          BoolText(!(first < otherFirst) &&
                   !(first > otherFirst) &&
                   !(first <= otherFirst) &&
                   !(first >= otherFirst)));

    auto pointer = first;

    int postfixIncrementOld = *pointer++;
    int postfixIncrementNew = *pointer;

    Check(postfixIncrementOld == 10 && postfixIncrementNew == 20,
          "Постфиксный ++",
          "старое = 10, новое = 20",
          "старое = " + std::to_string(postfixIncrementOld) +
          ", новое = " + std::to_string(postfixIncrementNew));

    int prefixIncrement = *++pointer;

    Check(prefixIncrement == 30,
          "Префиксный ++",
          "новое = 30",
          "новое = " + std::to_string(prefixIncrement));

    int postfixDecrementOld = *pointer--;
    int postfixDecrementNew = *pointer;

    Check(postfixDecrementOld == 30 && postfixDecrementNew == 20,
          "Постфиксный --",
          "старое = 30, новое = 20",
          "старое = " + std::to_string(postfixDecrementOld) +
          ", новое = " + std::to_string(postfixDecrementNew));

    pointer += 2;

    Check(pointer == last,
          "operator+=",
          "pointer == last",
          std::string("pointer == last: ") + BoolText(pointer == last));

    Throws<IndexOutOfRangeException>(
        [&] { ++pointer; },
        "Выход за правую границу",
        "IndexOutOfRangeException"
    );

    Throws<InvalidArgumentException>(
        [&] { (void)(first - otherFirst); },
        "Разность указателей из разных MemorySpan",
        "InvalidArgumentException"
    );

    MsPtr<int> empty;

    Throws<NullPointerException>(
        [&] { (void)*empty; },
        "Разыменование пустого MsPtr",
        "NullPointerException"
    );

    auto moved(std::move(pointer));

    Check(!pointer && moved == last,
          "Перемещение MsPtr",
          "старый пустой, новый == last",
          std::string("старый = ") + PtrText(static_cast<bool>(pointer)) +
          ", новый==last: " + BoolText(moved == last));

    moved = MsPtr<int>();

    Check(!moved,
          "Очистка MsPtr присваиванием пустого",
          "пустой",
          PtrText(static_cast<bool>(moved)));

    MemorySpan<std::string> strings(1);
    (*strings.Locate(0)).append("hello");

    Check(*strings.Get(0) == "hello",
          "Доступ к объекту через operator* MsPtr",
          "hello",
          *strings.Get(0));
}
