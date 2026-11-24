#include "Test.h"
#include "DynamicArray.h"

#include <memory>

struct ThrowOnCopy {
    int value = 0;
    ThrowOnCopy& operator=(const ThrowOnCopy& other) {
        if (other.value == 2) throw std::runtime_error("copy");
        value = other.value;
        return *this;
    }
};

int main() {
    return Run({
        {"Вставка элемента массива по ссылке при росте", [] {
            DynamicArray<std::string> array;
            array.push_back("длинная строка вне буфера SSO");
            array.push_back(array.GetRef(0));
            CHECK(array.GetRef(0) == array.GetRef(1));
            array.Resize(7);
            CHECK(array.GetRef(0) == array.GetRef(1) && array.GetRef(6).empty());
            array.Resize(0);
            CHECK(array.GetSize() == 0);
            Throws<IndexOutOfRangeException>([&] { array.GetRef(0); });
        }},
        {"Массив некопируемых значений", [] {
            DynamicArray<std::unique_ptr<int>> array;
            for (int i = 0; i < 65; ++i) array.push_back(std::make_unique<int>(i));
            CHECK(*array.GetRef(0) == 0 && *array.GetRef(64) == 64);
            array.pop_back();
            CHECK(array.GetSize() == 64);
        }},
        {"Исключение при копировании во время роста", [] {
            DynamicArray<ThrowOnCopy> array(2);
            array.GetRef(0).value = 1;
            array.GetRef(1).value = 2;
            Throws<std::runtime_error>([&] { array.Reserve(8); });
            CHECK(array.GetSize() == 2 && array.GetCapacity() == 2);
            CHECK(array.GetRef(0).value == 1 && array.GetRef(1).value == 2);
        }}
    });
}
