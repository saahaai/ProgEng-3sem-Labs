#include "Book.h"
#include "Experiments.h"
#include "Test.h"

#include <chrono>
#include <fstream>
#include <sstream>

using namespace experiments;

namespace {

class TestDirectory {
    std::filesystem::path directory_;

public:
    TestDirectory()
        : directory_(std::filesystem::temp_directory_path() /
                     ("lab2-text-test-" + std::to_string(std::chrono::steady_clock::now()
                                                             .time_since_epoch().count()))) {
        CHECK(std::filesystem::create_directory(directory_));
    }

    ~TestDirectory() {
        std::error_code error;
        std::filesystem::remove_all(directory_, error);
    }

    std::filesystem::path operator/(const char* name) const {
        return directory_ / std::filesystem::u8path(name);
    }
};

void Write(const std::filesystem::path& path, const std::string& text) {
    std::ofstream stream(path, std::ios::binary);
    stream << text;
    stream.close();
    CHECK(stream.good());
}

const Settings settings{1, 1, 2, 16, 4, 2026};

} // namespace

int main() {
    return Run({
        {"Большой литературный UTF-8 файл, N/U, три серии и прогресс", [] {
            const auto path = std::filesystem::path(LAB2_DATA_DIR) / "large.txt";
            std::vector<Phase> phases;
            std::vector<std::size_t> steps;
            const auto results = RunFile(Kind::All, settings, path, [&](Phase phase, std::size_t done, std::size_t total) {
                phases.push_back(phase);
                if (phase == Phase::Measuring) {
                    CHECK(total == 15);
                    steps.push_back(done);
                }
            });
            CHECK(phases.front() == Phase::Reading && phases.at(1) == Phase::Layout);
            CHECK(steps.size() == 16 && steps.front() == 0 && steps.back() == 15);
            CHECK(results.size() == 15 && results[0].kind == Kind::Comparison);
            CHECK(results[1].structure == Structure::AVL);
            CHECK(results[2].kind == Kind::Fixed && results[6].kind == Kind::Automatic);
            for (const auto& row : results) {
                CHECK(row.settings.occurrences == 122552 && row.settings.unique == 6439);
                CHECK(row.source == Source::File && row.fileName == "large.txt");
                CHECK(row.fileBytes == std::filesystem::file_size(path));
                CHECK(row.readMs >= 0 && row.readMs == results[0].readMs);
                CHECK(row.layoutMs >= 0 && row.layoutMs == results[0].layoutMs);
                if (row.structure == Structure::Hash) CHECK(row.collisions + row.nonEmptyBuckets == 6439);
            }
        }},
        {"Смешанный файл и книга используют одни и те же нормализованные ключи", [] {
            TestDirectory temp;
            const auto path = temp / "книга, тест.txt";
            const std::string text = "Ёж, ЁЖ! Еж. 2 002 word-2 2книга";
            Write(path, text);

            const auto fromFile = RunFile(Kind::Comparison, settings, path);
            CHECK(fromFile.front().fileBytes == text.size());
            std::ostringstream fileCsv;
            WriteCsv(fileCsv, fromFile);
            CHECK(fileCsv.str().find(",file,\"книга, тест.txt\",") != std::string::npos);

            Book book(text, 1200, 72, IndexMode::Both);
            std::vector<Phase> phases;
            const auto fromBook = RunBook(Kind::Comparison, settings, book,
                [&](Phase phase, std::size_t, std::size_t) { phases.push_back(phase); });
            CHECK(phases.front() == Phase::Preparing);
            for (auto phase : phases) CHECK(phase != Phase::Reading && phase != Phase::Layout);
            CHECK(fromBook.size() == fromFile.size());
            for (std::size_t i = 0; i < fromFile.size(); ++i) {
                CHECK(fromBook[i].settings.occurrences == 7 && fromFile[i].settings.occurrences == 7);
                CHECK(fromBook[i].settings.unique == 6 && fromFile[i].settings.unique == 6);
                CHECK(fromBook[i].source == Source::Book);
                CHECK(fromBook[i].positionBytes == fromFile[i].positionBytes);
                CHECK(fromBook[i].structuralBytes == fromFile[i].structuralBytes);
            }
            std::ostringstream bookCsv;
            WriteCsv(bookCsv, fromBook);
            CHECK(bookCsv.str().find(",book,,,\n") != std::string::npos);
        }},
        {"Пустой, неиндексируемый, некорректный и отсутствующий файл", [] {
            TestDirectory temp;
            const auto path = temp / "input.txt";
            Throws<InvalidArgumentException>([&] { RunFile(Kind::Comparison, settings, path); });
            for (const std::string text : {"", " …! 🌿\n", "abc\xED\xA0\x80"}) {
                Write(path, text);
                Throws<InvalidArgumentException>([&] { RunFile(Kind::Comparison, settings, path); });
            }
            Book empty("", 1200, 72);
            Throws<InvalidArgumentException>([&] { RunBook(Kind::Comparison, settings, empty); });
        }}
    });
}
