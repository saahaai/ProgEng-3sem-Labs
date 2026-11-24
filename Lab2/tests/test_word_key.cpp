#include "Test.h"
#include "Book.h"

#include <algorithm>
#include <random>
#include <vector>

int main() {
    return Run({
        {"Согласованный порядок ключей", [] {
            const std::vector<std::string> expected = {
                "е", "ель", "ё", "ёж", "ж", "я", "9я", "a", "aё", "b", "0a", "0",
                "00", "2", "002", "10", "99999999999999999999999", "100000000000000000000000", "12-34"
            };
            auto words = expected;
            std::mt19937 rng(11);
            std::shuffle(words.begin(), words.end(), rng);
            std::sort(words.begin(), words.end(), WordKey::Less);
            CHECK(words == expected);
        }},
        {"Транзитивность и эквивалентность равенству", [] {
            std::vector<std::string> keys = {"а", "ё", "е", "0", "000", "1", "01", "9-0", "a", "a-a", "1я"};
            const std::string alphabet[] = {"a", "b", "ю", "я", "ё", "1", "0", "-", "9"};
            std::mt19937 rng(342);
            for (int i = 0; i < 48; ++i) {
                std::string input;
                for (int j = 0; j < 5; ++j) input += alphabet[rng() % 9];
                auto key = Book::NormalizeQuery(input);
                if (!key.empty()) keys.push_back(key);
            }
            for (const auto& a : keys) {
                CHECK(!WordKey::Less(a, a));
                for (const auto& b : keys) {
                    bool ab = WordKey::Less(a, b), ba = WordKey::Less(b, a);
                    CHECK(!(ab && ba) && ((!ab && !ba) == (a == b)));
                    if (!ab) continue;
                    for (const auto& c : keys)
                        if (WordKey::Less(b, c)) CHECK(WordKey::Less(a, c));
                }
            }
        }}
    });
}
