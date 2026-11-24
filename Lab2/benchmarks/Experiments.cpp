#include "Experiments.h"
#include "Book.h"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <locale>
#include <ostream>
#include <random>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <string_view>
#include <unordered_set>

namespace experiments {
namespace {

using Clock = std::chrono::steady_clock;

struct Dataset {
    const DynamicArray<WordOccurrence>& occurrences;
    Result metadata;
    std::vector<std::string> hits;
    std::vector<std::string> misses;
};

std::string MakeKey(std::size_t id, bool hit) {
    const auto suffix = std::to_string(id);
    if (id % 2 == 0) return (hit ? "ключ" : "слог") + suffix;
    return (hit ? "word" : "miss") + suffix;
}

double Median(std::vector<double>& samples) {
    std::sort(samples.begin(), samples.end());
    const auto middle = samples.size() / 2;
    return (samples[middle] + samples[(samples.size() - 1) / 2]) / 2;
}

void Notify(const Progress& progress, Phase phase, std::size_t completed = 0, std::size_t total = 0) {
    if (progress) progress(phase, completed, total);
}

Book Layout(std::string text, int repeats, Result& metadata, const Progress& progress) {
    Notify(progress, Phase::Layout, 0, repeats);
    std::vector<double> times;
    for (int i = 0; i < repeats; ++i) {
        auto input = i + 1 == repeats ? std::move(text) : text;
        const auto start = Clock::now();
        Book book(std::move(input), 1200, 72, IndexMode::None);
        times.push_back(std::chrono::duration<double, std::milli>(Clock::now() - start).count());
        Notify(progress, Phase::Layout, i + 1, repeats);
        if (i + 1 == repeats) {
            metadata.layoutMs = Median(times);
            return book;
        }
    }
    throw std::logic_error("Не заданы повторы разметки");
}

std::string GenerateText(const Settings& settings, std::mt19937& rng) {
    std::vector<std::size_t> keys;
    keys.reserve(settings.occurrences);
    for (std::size_t i = 0; i < settings.unique; ++i) keys.push_back(i);
    while (keys.size() < settings.occurrences) keys.push_back(rng() % settings.unique);
    // Вместе с mt19937 эта перестановка воспроизводится и между реализациями STL.
    for (std::size_t i = keys.size(); i > 1; --i) std::swap(keys[i - 1], keys[rng() % i]);

    std::string text;
    for (auto id : keys) {
        if (!text.empty()) text.push_back(' ');
        text += MakeKey(id, true);
    }
    return text;
}

void GenerateQueries(Dataset& data, const Settings& settings, std::mt19937& rng) {
    const auto queryCount = std::min<std::size_t>(settings.unique, 10000);
    for (std::size_t i = 0; i < queryCount; ++i) {
        const auto id = rng() % settings.unique;
        data.hits.push_back(MakeKey(id, true));
        data.misses.push_back(MakeKey(id, false));
    }
}

Settings PrepareTextQueries(Dataset& data, Settings settings) {
    std::unordered_set<std::string_view> present;
    std::vector<std::string_view> words;
    for (int i = 0; i < data.occurrences.GetSize(); ++i) {
        const auto& word = data.occurrences.GetRef(i).word;
        if (present.emplace(word).second) words.push_back(word);
    }
    settings.occurrences = data.occurrences.GetSize();
    settings.unique = words.size();
    if (words.empty()) throw InvalidArgumentException("Нет индексируемых слов (N = 0, U = 0)");

    std::mt19937 rng(settings.seed);
    const auto queryCount = std::min<std::size_t>(words.size(), 10000);
    for (std::size_t i = 0; i < queryCount; ++i) {
        data.hits.emplace_back(words[rng() % words.size()]);
        auto absent = data.hits.back();
        do { absent.push_back('0'); } while (present.count(absent));
        data.misses.push_back(std::move(absent));
    }
    return settings;
}

template <class Index, class Key>
double MeasureFind(const Index& index, const std::vector<Key>& queries, bool mustExist) {
    const std::size_t cycles = (100000 + queries.size() - 1) / queries.size();
    const auto count = cycles * queries.size();
    std::size_t found = 0;
    const auto start = Clock::now();
    for (std::size_t i = 0; i < cycles; ++i)
        for (const auto& key : queries) found += index.Find(key) != nullptr;
    const auto end = Clock::now();
    if (found != (mustExist ? count : 0))
        throw std::logic_error("Эксперимент обнаружил ошибку поиска");
    return std::chrono::duration<double, std::nano>(end - start).count() / count;
}

template <class Build, class Key>
Result Measure(Result result, Build build, const std::vector<Key>& hits,
               const std::vector<Key>& misses, DynamicArray<IndexEntry>* sample = nullptr) {
    std::vector<double> buildTimes, hitTimes, missTimes, alphabeticalTimes;
    for (int repeat = 0; repeat < result.settings.repeats; ++repeat) {
        const auto start = Clock::now();
        const auto index = build();
        const auto built = Clock::now();
        if (index.Size() != result.settings.unique)
            throw std::logic_error("Эксперимент обнаружил расхождение числа ключей");

        buildTimes.push_back(std::chrono::duration<double, std::milli>(built - start).count());
        if (repeat % 2 == 0) {
            hitTimes.push_back(MeasureFind(index, hits, true));
            missTimes.push_back(MeasureFind(index, misses, false));
        } else {
            missTimes.push_back(MeasureFind(index, misses, false));
            hitTimes.push_back(MeasureFind(index, hits, true));
        }
        const auto sortStart = Clock::now();
        auto sorted = Book::AlphabeticalIndex(index);
        const auto sortEnd = Clock::now();
        if (static_cast<std::size_t>(sorted.GetSize()) != index.Size())
            throw std::logic_error("Эксперимент обнаружил ошибку вывода указателя");
        alphabeticalTimes.push_back(std::chrono::duration<double, std::milli>(sortEnd - sortStart).count());

        if (repeat == 0) {
            auto countPositions = [&](const auto&, const Book::Positions& positions) {
                result.positionBytes += positions.GetCapacity() * sizeof(Position);
            };
            if constexpr (std::is_same_v<std::decay_t<decltype(index)>, Book::HashIndex>) {
                result.finalBuckets = index.BucketCount();
                result.rehashes = index.RehashCount();
                result.nonEmptyBuckets = index.NonEmptyBucketCount();
                result.maxChain = index.MaxChainLength();
                result.collisions = index.Size() - result.nonEmptyBuckets;
                result.load = index.LoadFactor();
                result.structuralBytes = index.EstimatedStructuralBytes();
                index.ForEach(countPositions);
            } else {
                result.structuralBytes = sizeof(index) + index.Size() * sizeof(Book::AVLIndex::Node);
                index.Traverse(TreeOrder::LKP, countPositions);
            }
            if (sample) *sample = std::move(sorted);
        }
    }
    result.buildMs = Median(buildTimes);
    result.hitNs = Median(hitTimes);
    result.missNs = Median(missTimes);
    result.alphabeticalMs = Median(alphabeticalTimes);
    return result;
}

Result MeasureHash(Kind kind, const Settings& settings, const Dataset& data,
                   DynamicArray<IndexEntry>* sample = nullptr) {
    Result result = data.metadata;
    result.kind = kind;
    result.settings = settings;
    return Measure(result, [&] {
        return Book::BuildHashIndex(data.occurrences, settings.initialBuckets,
                                    kind != Kind::Fixed, settings.growthFactor);
    }, data.hits, data.misses, sample);
}

Result MeasureAVL(const Settings& settings, const Dataset& data, DynamicArray<IndexEntry>& sample) {
    std::vector<WordKey> hits, misses;
    for (const auto& key : data.hits) hits.push_back({key});
    for (const auto& key : data.misses) misses.push_back({key});
    Result result = data.metadata;
    result.structure = Structure::AVL;
    result.settings = settings;
    return Measure(result, [&] { return Book::BuildAVLIndex(data.occurrences); }, hits, misses, &sample);
}

const char* KindName(Kind kind) {
    switch (kind) {
        case Kind::Comparison: return "comparison";
        case Kind::Fixed: return "fixed";
        case Kind::Automatic: return "automatic";
        case Kind::All: return "all";
    }
    throw std::logic_error("Неизвестный эксперимент");
}

void ValidateSettings(const Settings& settings) {
    if (settings.repeats < 2 || settings.repeats > 30 ||
        settings.initialBuckets == 0 || settings.initialBuckets > 1000000 ||
        settings.growthFactor < 2 || settings.growthFactor > 8)
        throw InvalidArgumentException("Недопустимые параметры эксперимента");
}

std::vector<Result> MeasureDataset(Kind kind, const Settings& settings, const Dataset& data,
                                   const Progress& progress) {
    const bool compare = kind == Kind::All || kind == Kind::Comparison;
    const bool fixed = kind == Kind::All || kind == Kind::Fixed;
    const bool automatic = kind == Kind::All || kind == Kind::Automatic;
    std::vector<std::size_t> fixedCounts, autoCounts;
    if (fixed) {
        for (auto count : {std::max<std::size_t>(1, settings.unique / 8),
                           std::max<std::size_t>(1, settings.unique / 2),
                           settings.unique, settings.unique * 2})
            if (fixedCounts.empty() || fixedCounts.back() != count) fixedCounts.push_back(count);
    }
    if (automatic) {
        for (auto count : {settings.initialBuckets, settings.initialBuckets * 8, settings.initialBuckets * 64})
            if (count <= 1000000) autoCounts.push_back(count);
    }
    const auto total = (compare ? 2 : 0) + fixedCounts.size() +
                       autoCounts.size() * (settings.growthFactor > 3 ? 3 : 2);
    std::vector<Result> results;
    auto append = [&](Result row) {
        results.push_back(std::move(row));
        Notify(progress, Phase::Measuring, results.size(), total);
    };
    Notify(progress, Phase::Measuring, 0, total);
    if (compare) {
        DynamicArray<IndexEntry> hashSample, avlSample;
        append(MeasureHash(Kind::Comparison, settings, data, &hashSample));
        append(MeasureAVL(settings, data, avlSample));
        if (!Book::EqualIndexes(hashSample, avlSample))
            throw std::logic_error("Указатели HashMap и AVLTree различаются");
    }
    for (auto count : fixedCounts) {
        auto config = settings;
        config.initialBuckets = count;
        append(MeasureHash(Kind::Fixed, config, data));
    }
    for (auto count : autoCounts) {
        auto config = settings;
        config.initialBuckets = count;
        for (std::size_t factor : {2, 3}) {
            config.growthFactor = factor;
            append(MeasureHash(Kind::Automatic, config, data));
        }
        if (settings.growthFactor > 3) {
            config.growthFactor = settings.growthFactor;
            append(MeasureHash(Kind::Automatic, config, data));
        }
    }
    return results;
}

} // namespace

std::vector<Result> Run(Kind kind, const Settings& settings, const Progress& progress) {
    ValidateSettings(settings);
    if (settings.unique == 0 || settings.unique > settings.occurrences || settings.occurrences > 1000000)
        throw InvalidArgumentException("Недопустимое число вхождений или ключей");
    Notify(progress, Phase::Preparing);
    std::mt19937 rng(settings.seed);
    Result metadata;
    const auto book = Layout(GenerateText(settings, rng), settings.repeats, metadata, progress);
    if (static_cast<std::size_t>(book.GetOccurrences().GetSize()) != settings.occurrences)
        throw std::logic_error("Эксперимент обнаружил расхождение числа вхождений");
    Dataset data{book.GetOccurrences(), metadata, {}, {}};
    GenerateQueries(data, settings, rng);
    return MeasureDataset(kind, settings, data, progress);
}

std::vector<Result> RunFile(Kind kind, const Settings& settings, const std::filesystem::path& path,
                            const Progress& progress) {
    ValidateSettings(settings);
    Notify(progress, Phase::Reading);
    Result metadata;
    metadata.source = Source::File;
    metadata.fileName = path.filename().u8string();
    const auto start = Clock::now();
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    if (!input) throw InvalidArgumentException("Не удалось открыть текстовый файл");
    const auto size = input.tellg();
    if (size < 0 || size > static_cast<std::streamoff>(MaxTextFileBytes))
        throw InvalidArgumentException("Размер текстового файла должен быть не больше 64 МиБ");
    metadata.fileBytes = static_cast<std::size_t>(size);
    std::string text(metadata.fileBytes, '\0');
    input.seekg(0);
    if (!input.read(text.data(), size) || input.peek() != std::char_traits<char>::eof() || input.bad())
        throw InvalidArgumentException("Не удалось прочитать файл целиком");
    input.close();
    metadata.readMs = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    const auto book = Layout(std::move(text), settings.repeats, metadata, progress);
    Notify(progress, Phase::Preparing);
    Dataset data{book.GetOccurrences(), metadata, {}, {}};
    const auto measured = PrepareTextQueries(data, settings);
    return MeasureDataset(kind, measured, data, progress);
}

std::vector<Result> RunBook(Kind kind, const Settings& settings, const Book& book, const Progress& progress) {
    ValidateSettings(settings);
    Notify(progress, Phase::Preparing);
    Dataset data{book.GetOccurrences(), {}, {}, {}};
    data.metadata.source = Source::Book;
    const auto measured = PrepareTextQueries(data, settings);
    return MeasureDataset(kind, measured, data, progress);
}

void WriteCsv(std::ostream& output, const std::vector<Result>& results) {
    output.imbue(std::locale::classic());
    // Старый формат сохраняется для существующей серии на сгенерированных данных.
    const bool textSources = std::any_of(results.begin(), results.end(), [](const auto& row) {
        return row.source != Source::Generated;
    });
    output << std::fixed << std::setprecision(6)
           << "experiment,structure,N,U,seed,repeats,initial_buckets,growth_factor,final_buckets,rehashes,"
              "nonempty_buckets,max_chain,current_collisions,load_factor,structural_bytes,position_bytes,"
              "layout_ms,build_ms,hit_ns,miss_ns,alphabetical_ms";
    if (textSources) output << ",source,file_name,file_bytes,read_ms";
    output << '\n';
    for (const auto& row : results) {
        const auto& s = row.settings;
        output << KindName(row.kind) << ',' << (row.structure == Structure::Hash ? "HashMap" : "AVLTree")
               << ',' << s.occurrences << ',' << s.unique << ',' << s.seed << ',' << s.repeats << ',';
        if (row.structure == Structure::AVL) {
            output << ",,,,,,,,";
        } else {
            output << s.initialBuckets << ',';
            if (row.kind != Kind::Fixed) output << s.growthFactor;
            output << ',' << row.finalBuckets << ',' << row.rehashes << ',' << row.nonEmptyBuckets
                   << ',' << row.maxChain << ',' << row.collisions << ',' << row.load << ',';
        }
        output << row.structuralBytes << ',' << row.positionBytes << ',';
        if (row.source != Source::Book) output << row.layoutMs;
        output << ',' << row.buildMs << ',' << row.hitNs << ',' << row.missNs << ',' << row.alphabeticalMs;
        if (textSources) {
            if (row.source == Source::File) {
                output << ",file,\"";
                for (char ch : row.fileName) {
                    if (ch == '"') output << '"';
                    output << ch;
                }
                output << "\"," << row.fileBytes << ',' << row.readMs;
            } else {
                output << (row.source == Source::Book ? ",book,,," : ",generated,,,");
            }
        }
        output << '\n';
    }
    if (!output) throw std::runtime_error("Не удалось записать CSV");
}
} // namespace experiments
