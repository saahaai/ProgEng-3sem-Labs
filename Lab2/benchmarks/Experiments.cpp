#include "Experiments.h"
#include "Book.h"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <locale>
#include <optional>
#include <ostream>
#include <random>
#include <stdexcept>
#include <string>
#include <type_traits>

namespace experiments {
namespace {

using Clock = std::chrono::steady_clock;

struct Dataset {
    std::optional<Book> book;
    double layoutMs = 0;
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

Dataset Prepare(const Settings& settings) {
    Dataset data;
    std::mt19937 rng(settings.seed);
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
    std::vector<double> layoutTimes;
    for (int i = 0; i < settings.repeats; ++i) {
        auto input = text;
        const auto start = Clock::now();
        Book book(std::move(input), 1200, 72, IndexMode::None);
        const auto end = Clock::now();
        layoutTimes.push_back(std::chrono::duration<double, std::milli>(end - start).count());
        if (i == settings.repeats - 1) data.book.emplace(std::move(book));
    }
    data.layoutMs = Median(layoutTimes);
    if (static_cast<std::size_t>(data.book->GetOccurrences().GetSize()) != settings.occurrences)
        throw std::logic_error("Эксперимент обнаружил расхождение числа вхождений");

    const auto queryCount = std::min<std::size_t>(settings.unique, 10000);
    for (std::size_t i = 0; i < queryCount; ++i) {
        const auto id = rng() % settings.unique;
        data.hits.push_back(MakeKey(id, true));
        data.misses.push_back(MakeKey(id, false));
    }
    return data;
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
    Result result;
    result.kind = kind;
    result.settings = settings;
    result.layoutMs = data.layoutMs;
    return Measure(result, [&] {
        return Book::BuildHashIndex(data.book->GetOccurrences(), settings.initialBuckets,
                                    kind != Kind::Fixed, settings.growthFactor);
    }, data.hits, data.misses, sample);
}

Result MeasureAVL(const Settings& settings, const Dataset& data, DynamicArray<IndexEntry>& sample) {
    std::vector<WordKey> hits, misses;
    for (const auto& key : data.hits) hits.push_back({key});
    for (const auto& key : data.misses) misses.push_back({key});
    Result result;
    result.structure = Structure::AVL;
    result.settings = settings;
    result.layoutMs = data.layoutMs;
    return Measure(result, [&] { return Book::BuildAVLIndex(data.book->GetOccurrences()); }, hits, misses, &sample);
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

} // namespace

std::vector<Result> Run(Kind kind, const Settings& settings) {
    if (settings.unique == 0 || settings.unique > settings.occurrences ||
        settings.occurrences > 1000000 || settings.repeats < 2 || settings.repeats > 30 ||
        settings.initialBuckets == 0 || settings.initialBuckets > 1000000 ||
        settings.growthFactor < 2 || settings.growthFactor > 8)
        throw InvalidArgumentException("Недопустимые параметры эксперимента");

    const auto data = Prepare(settings);
    std::vector<Result> results;
    if (kind == Kind::All || kind == Kind::Comparison) {
        DynamicArray<IndexEntry> hashSample, avlSample;
        results.push_back(MeasureHash(Kind::Comparison, settings, data, &hashSample));
        results.push_back(MeasureAVL(settings, data, avlSample));
        if (!Book::EqualIndexes(hashSample, avlSample))
            throw std::logic_error("Указатели HashMap и AVLTree различаются");
    }
    if (kind == Kind::All || kind == Kind::Fixed) {
        auto config = settings;
        std::size_t previous = 0;
        for (auto count : {std::max<std::size_t>(1, config.unique / 8),
                           std::max<std::size_t>(1, config.unique / 2), config.unique, config.unique * 2}) {
            if (count == previous) continue;
            config.initialBuckets = count;
            results.push_back(MeasureHash(Kind::Fixed, config, data));
            previous = count;
        }
    }
    if (kind == Kind::All || kind == Kind::Automatic) {
        auto config = settings;
        for (auto count : {settings.initialBuckets, settings.initialBuckets * 8, settings.initialBuckets * 64}) {
            if (count > 1000000) break;
            config.initialBuckets = count;
            for (std::size_t factor : {2, 3}) {
                config.growthFactor = factor;
                results.push_back(MeasureHash(Kind::Automatic, config, data));
            }
            if (settings.growthFactor > 3) {
                config.growthFactor = settings.growthFactor;
                results.push_back(MeasureHash(Kind::Automatic, config, data));
            }
        }
    }
    return results;
}

void WriteCsv(std::ostream& output, const std::vector<Result>& results) {
    output.imbue(std::locale::classic());
    output << std::fixed << std::setprecision(6)
           << "experiment,structure,N,U,seed,repeats,initial_buckets,growth_factor,final_buckets,rehashes,"
              "nonempty_buckets,max_chain,current_collisions,load_factor,structural_bytes,position_bytes,"
              "layout_ms,build_ms,hit_ns,miss_ns,alphabetical_ms\n";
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
        output << row.structuralBytes << ',' << row.positionBytes << ',' << row.layoutMs << ',' << row.buildMs << ','
               << row.hitNs << ',' << row.missNs << ',' << row.alphabeticalMs << '\n';
    }
    if (!output) throw std::runtime_error("Не удалось записать CSV");
}
} // namespace experiments
