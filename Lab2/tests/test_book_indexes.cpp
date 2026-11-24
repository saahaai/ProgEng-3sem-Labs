#include "Test.h"
#include "Book.h"

#include <map>
#include <random>
#include <set>

int main() {
    return Run({
        {"Повторы в строке и на разных страницах", [] {
            Book book("Ёж ёж ЁЖ ёж ЁЖ ёж Ёж", 17, 5);
            CHECK(book.GetOccurrences().GetSize() == 7);
            CHECK(book.GetHashIndex().Size() == 1 && book.GetAVLIndex().Size() == 1);
            const auto* hash = book.FindHash(" «ЁЖ!» ");
            const auto* avl = book.FindAVL("Ёж");
            CHECK(hash && avl && hash->GetSize() == 4 && avl->GetSize() == 4);
            const Position expected[] = {{1, 1}, {1, 2}, {2, 1}, {2, 2}};
            for (int i = 0; i < 4; ++i) {
                CHECK(hash->GetRef(i).page == expected[i].page);
                CHECK(avl->GetRef(i).line == expected[i].line);
            }
            auto pages = book.FindHashPages("ёж");
            CHECK(pages.GetSize() == 2 && pages.GetRef(0) == 1 && pages.GetRef(1) == 2);
            CHECK(book.FindAVLPages("ёж").GetSize() == 2);
            CHECK(!book.FindHash("ёж ёж") && !book.FindAVL("missing"));
            CHECK(book.FindHashPages("missing").GetSize() == 0);
        }},
        {"Режимы построения и одинаковый вывод", [] {
            for (auto mode : {IndexMode::None, IndexMode::Hash, IndexMode::AVL, IndexMode::Both}) {
                Book book("Привет,мир! NO-1 ёлка 12 2 002 12-34 a1я 2к", 100, 40, mode, 1, false);
                CHECK(book.GetOccurrences().GetSize() == 10);
                bool hash = mode == IndexMode::Hash || mode == IndexMode::Both;
                bool avl = mode == IndexMode::AVL || mode == IndexMode::Both;
                CHECK(book.GetHashIndex().Size() == (hash ? 10 : 0));
                CHECK(book.GetAVLIndex().Size() == (avl ? 10 : 0));
                if (mode == IndexMode::Both)
                    CHECK(Book::EqualIndexes(book.GetHashAlphabeticalIndex(), book.GetAVLAlphabeticalIndex()));
            }
        }},
        {"Воспроизводимый смешанный текст против эталона", [] {
            const std::string words[] = {"Ель", "Ёлка", "Мир", "table", "FILE", "001", "1", "d-2", "2яA"};
            const std::string keys[] = {"ель", "ёлка", "мир", "table", "file", "001", "1", "d-2", "2яa"};
            const int lengths[] = {3, 4, 3, 5, 4, 3, 1, 3, 3};
            using Point = std::pair<std::size_t, std::size_t>;
            std::map<std::string, std::set<Point>> expected;
            std::mt19937 rng(620);
            std::string text;
            std::size_t page = 1, line = 1;
            int pageUsed = 0, lineUsed = 0;
            for (int i = 0; i < 6000; ++i) {
                const auto choice = rng() % 9;
                const int len = lengths[choice] + 1;
                text += words[choice] + ((i % 2) ? ",\n" : "!  ");
                const int capacity = page == 1 ? 23 : page % 10 == 0 ? 35 : 47;
                if (pageUsed != 0 && pageUsed + 1 + len > capacity) {
                    ++page;
                    line = 1;
                    pageUsed = lineUsed = 0;
                }
                if (lineUsed != 0 && lineUsed + 1 + len > 11) {
                    ++line;
                    lineUsed = 0;
                }
                pageUsed += len + (pageUsed != 0);
                lineUsed += len + (lineUsed != 0);
                expected[keys[choice]].emplace(page, line);
            }
            Book book(text, 47, 11, IndexMode::Both, 2, true, 3);
            CHECK(book.PageCount() == page && book.GetOccurrences().GetSize() == 6000);
            auto hash = book.GetHashAlphabeticalIndex();
            auto avl = book.GetAVLAlphabeticalIndex();
            CHECK(Book::EqualIndexes(hash, avl) && hash.GetSize() == 9);
            for (int i = 0; i < hash.GetSize(); ++i) {
                const auto& entry = hash.GetRef(i);
                std::set<Point> actual;
                for (int j = 0; j < entry.positions.GetSize(); ++j) {
                    auto point = entry.positions.GetRef(j);
                    CHECK(actual.emplace(point.page, point.line).second);
                }
                CHECK(actual == expected.at(entry.word));
                if (i > 0) CHECK(WordKey::Less(hash.GetRef(i - 1).word, entry.word));
            }
        }}
    });
}
