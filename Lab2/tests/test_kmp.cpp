#include "Test.h"
#include "KMP.h"

#include <initializer_list>
#include <random>

namespace {

bool Contains(const std::string& text, const std::string& pattern) {
    return KMP::Contains(text, pattern, KMP::PrefixFunction(pattern));
}

void CheckPrefix(const std::string& pattern, std::initializer_list<int> expected) {
    const auto prefix = KMP::PrefixFunction(pattern);
    CHECK(prefix.GetSize() == static_cast<int>(expected.size()));
    int index = 0;
    for (int value : expected) CHECK(prefix.GetRef(index++) == value);
}

}

int main() {
    return Run({
        {"Префикс-функция", [] {
            CheckPrefix("", {});
            CheckPrefix("a", {0});
            CheckPrefix("ababaca", {0, 0, 1, 2, 3, 0, 1});
            CheckPrefix("aaaa", {0, 1, 2, 3});
        }},
        {"Начало, середина, конец и полное совпадение", [] {
            CHECK(Contains("abcxyz", "abc"));
            CHECK(Contains("xyzabcxyz", "abc"));
            CHECK(Contains("xyzabc", "abc"));
            CHECK(Contains("abc", "abc"));
        }},
        {"Повторы и многократные откаты", [] {
            CHECK(Contains("aaaaaab", "aaab"));
            CHECK(Contains("abababaxababaca", "ababaca"));
            CHECK(!Contains("abababaxabababa", "ababaca"));
        }},
        {"Пустые строки и отсутствие совпадений", [] {
            CHECK(Contains("", ""));
            CHECK(Contains("abc", ""));
            CHECK(!Contains("", "abc"));
            CHECK(!Contains("abc", "abcd"));
            CHECK(!Contains("abc", "xyz"));
        }},
        {"Поиск в UTF-8 и буквенно-цифровых словах", [] {
            CHECK(Contains("берёза", "рёз"));
            CHECK(Contains("alphabetical", "bet"));
            CHECK(Contains("слово-word123abc", "во-word12"));
            CHECK(Contains("item123abc", "123a"));
            CHECK(!Contains("берёза", "рез"));
        }},
        {"50 000 сравнений со std::string::find", [] {
            std::mt19937 random(2026);
            const auto generate = [&](std::size_t length) {
                std::string result(length, 'a');
                for (char& c : result) c = "ab01"[random() % 4];
                return result;
            };
            for (int i = 0; i < 50000; ++i) {
                const auto text = generate(random() % 129);
                auto pattern = generate(random() % 33);
                if (i % 2 == 0) {
                    const auto offset = random() % (text.size() + 1);
                    pattern = text.substr(offset, pattern.size());
                }
                CHECK(Contains(text, pattern) == (text.find(pattern) != std::string::npos));
            }
        }}
    });
}
