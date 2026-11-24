#include "Test.h"
#include "Book.h"

int main() {
    return Run({
        {"Пустой и пробельный ввод", [] {
            for (const auto* text : {"", " \n\t ", "\xEF\xBB\xBF"}) {
                Book book(text, 10, 5);
                CHECK(book.PageCount() == 0 && book.GetOccurrences().GetSize() == 0);
                Throws<InvalidArgumentException>([&] { book.GetPage(0); });
                Throws<InvalidArgumentException>([&] { book.GetPage(1); });
            }
        }},
        {"Страница с пунктуацией без ключей", [] {
            Book book("! 🌿 —", 10, 5);
            CHECK(book.PageCount() == 1 && book.GetPage(1).lines.GetRef(0) == "! 🌿 —");
            CHECK(book.GetHashIndex().Size() == 0 && book.GetAVLIndex().Size() == 0);
        }},
        {"Разделитель на границе строк и точная вместимость", [] {
            Book book("А\nБ  В\tГ Д Е", 10, 3);
            CHECK(book.PageCount() == 2);
            CHECK(book.GetPage(1).lines.GetSize() == 2);
            CHECK(book.GetPage(1).lines.GetRef(0) == "А Б");
            CHECK(book.GetPage(1).lines.GetRef(1) == "В");
            CHECK(book.GetPage(2).lines.GetRef(0) == "Г Д");
            CHECK(book.GetPage(2).lines.GetRef(1) == "Е");
            CHECK(book.FindAVL("в")->GetRef(0).page == 1);
            CHECK(book.FindAVL("в")->GetRef(0).line == 2);
        }},
        {"Первая, десятая, двадцатая и тридцатая страницы", [] {
            std::string text;
            for (int i = 0; i < 150; ++i) text += "ёж ";
            Book book(text, 13, 2);
            CHECK(book.PageCount() == 39);
            std::size_t total = 0;
            for (std::size_t page = 1; page <= book.PageCount(); ++page) {
                int expected = page == 1 ? 2 : (page == 39 || page % 10 == 0 ? 3 : 4);
                CHECK(book.GetPage(page).lines.GetSize() == expected);
                total += expected;
            }
            CHECK(total == 150);
        }},
        {"Невозможное размещение и ошибочные вместимости", [] {
            Throws<InvalidArgumentException>([] { Book book("", 0, 1); });
            Throws<InvalidArgumentException>([] { Book book("", 1, 0); });
            Throws<InvalidArgumentException>([] { Book book("ёж", 10, 1); });
            Throws<InvalidArgumentException>([] { Book book("Ёж", 3, 2); });
            const std::string fullPages = "a bbbb bbbb bbbb bbbb bbbb bbbb bbbb bbbb ";
            Throws<InvalidArgumentException>([&] { Book book(fullPages + "word", 5, 4); });
            Book book(fullPages + "Ёж!", 5, 4);
            CHECK(book.PageCount() == 10 && book.GetPage(10).lines.GetRef(0) == "Ёж!");
        }}
    });
}
