#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <iosfwd>
#include <string>
#include <vector>

class Book;

namespace experiments {

enum class Kind { Comparison, Fixed, Automatic, All };
enum class Structure { Hash, AVL };
enum class Source { Generated, File, Book };
enum class Phase { Reading, Layout, Preparing, Measuring };
using Progress = std::function<void(Phase, std::size_t completed, std::size_t total)>;

struct Settings {
    std::size_t occurrences = 40000;
    std::size_t unique = 10000;
    int repeats = 5;
    std::size_t initialBuckets = 16;
    std::size_t growthFactor = 4;
    std::uint32_t seed = 2026;
};

struct Result {
    Kind kind = Kind::Comparison;
    Structure structure = Structure::Hash;
    Settings settings;
    std::size_t finalBuckets = 0;
    std::size_t rehashes = 0;
    std::size_t nonEmptyBuckets = 0;
    std::size_t maxChain = 0;
    std::size_t collisions = 0;
    double load = 0;
    std::size_t structuralBytes = 0;
    std::size_t positionBytes = 0;
    double layoutMs = 0;
    double buildMs = 0;
    double hitNs = 0;
    double missNs = 0;
    double alphabeticalMs = 0;
    Source source = Source::Generated;
    std::string fileName;
    std::size_t fileBytes = 0;
    double readMs = 0;
};

constexpr std::size_t MaxTextFileBytes = 64 * 1024 * 1024;
std::vector<Result> Run(Kind kind, const Settings& settings, const Progress& progress = {});
std::vector<Result> RunFile(Kind kind, const Settings& settings, const std::filesystem::path& path,
                            const Progress& progress = {});
std::vector<Result> RunBook(Kind kind, const Settings& settings, const Book& book,
                            const Progress& progress = {});
void WriteCsv(std::ostream& output, const std::vector<Result>& results);

} // namespace experiments
