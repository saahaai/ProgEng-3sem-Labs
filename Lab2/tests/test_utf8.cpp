#include "Test.h"
#include "Book.h"

int main() {
    return Run({
        {"Некорректный UTF-8 во вводе и запросе", [] {
            for (const std::string bad : {"\x80", "\xC0\xAF", "\xE0\x80\xAF",
                                          "\xF0\x80\x80\xAF", "\xED\xA0\x80",
                                          "\xF4\x90\x80\x80", "\xF5\x80\x80\x80",
                                          "\xE2\x82", "\xD0!", "word-\xC2"}) {
                Throws<InvalidArgumentException>([&] { Book::ValidateUtf8(bad); });
                Throws<InvalidArgumentException>([&] { Book book(bad, 80, 20); });
                Throws<InvalidArgumentException>([&] { Book::NormalizeQuery(bad); });
            }
        }},
        {"Граничные скалярные значения и BOM", [] {
            Book::ValidateUtf8("\x7F\xC2\x80\xDF\xBF\xE0\xA0\x80\xEF\xBF\xBF"
                               "\xF0\x90\x80\x80\xF4\x8F\xBF\xBF");
            Book book("\xEF\xBB\xBF" "Ё😀", 4, 2);
            CHECK(book.GetPage(1).lines.GetRef(0) == "Ё😀");
            CHECK(book.GetText() == "\xEF\xBB\xBF" "Ё😀");
            CHECK(book.FindAVL("ё") != nullptr);
        }},
        {"Пробельные разделители Unicode", [] {
            Book book(" \tABC\r\n\xC2\xA0" "Ёлка\xE3\x80\x80" "🌿 ", 60, 20);
            CHECK(book.GetPage(1).lines.GetRef(0) == "ABC Ёлка 🌿");
            CHECK(book.GetOccurrences().GetSize() == 2);
        }},
        {"Запросы, дефисы и пунктуация", [] {
            CHECK(Book::NormalizeQuery(" «ЁЖ-2» ") == "ёж-2");
            CHECK(Book::NormalizeQuery("--HELLO-") == "hello");
            CHECK(Book::NormalizeQuery("Ё--Ж").empty());
            CHECK(Book::NormalizeQuery("HELLO\nМир").empty());
            CHECK(Book::NormalizeQuery("💡!!!").empty());
            CHECK(Book::NormalizeQuery("С++") == "с");
            CHECK(Book::NormalizeQuery("1-testЁ") == "1-testё");
        }}
    });
}
