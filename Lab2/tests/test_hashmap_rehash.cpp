#include "Test.h"
#include "HashMap.h"

#include <memory>
#include <random>
#include <unordered_map>

struct MoveFailure {
    MoveFailure() = default;
    MoveFailure(MoveFailure&&) { throw std::runtime_error("move"); }
};

int main() {
    return Run({
        {"Ручная перестройка и адреса значений", [] {
            HashMap<std::unique_ptr<int>> map(3, false);
            map.Add("a", std::make_unique<int>(10));
            map.Add("b", std::make_unique<int>(20));
            auto* address = map.Find("a");
            map.Rehash(1);
            CHECK(map.Find("a") == address && *map.Get("b") == 20);
            CHECK(map.RehashCount() == 1 && map.CollisionCount() == 1);
            map.Rehash(1);
            CHECK(map.RehashCount() == 1);
            map.Rehash(11);
            CHECK(map.Find("a") == address && *map.Get("a") == 10);
            CHECK(map.RehashCount() == 2);
            CHECK(map.TryRemove("a") && map.TryRemove("b") && map.BucketCount() == 11);
        }},
        {"Многократные расширения и сжатия", [] {
            for (std::size_t factor : {2, 3, 5}) {
                HashMap<int> map(1, true, factor);
                for (int round = 0; round < 3; ++round) {
                    for (int i = 0; i < 700; ++i) {
                        map.Add(std::to_string(i), i);
                        CHECK(map.LoadFactor() <= 0.75);
                    }
                    auto expanded = map.BucketCount();
                    CHECK(expanded > 700 && map.RehashCount() > 1);
                    for (int i = 0; i < 700; ++i) {
                        CHECK(map.Get(std::to_string(i)) == i);
                        CHECK(map.TryRemove(std::to_string(i)));
                    }
                    CHECK(map.Size() == 0 && map.BucketCount() < expanded);
                }
            }
        }},
        {"Восстановление заполнения после ручного сжатия", [] {
            HashMap<int> map;
            for (int i = 0; i < 256; ++i) map.Add(std::to_string(i), i);
            map.Rehash(1);
            CHECK(map.MaxChainLength() == 256);
            map.Add("plus", 1);
            CHECK(map.LoadFactor() <= 0.75 && map.Get("255") == 255);
        }},
        {"Ошибочные параметры и переполнение", [] {
            auto max = std::numeric_limits<std::size_t>::max();
            Throws<InvalidArgumentException>([] { HashMap<int> map(0); });
            Throws<InvalidArgumentException>([] { HashMap<int> map(2, true, 1); });
            Throws<OverflowException>([&] { HashMap<int> map(max); });
            HashMap<int> map(1, true, max);
            Throws<OverflowException>([&] { map.Insert("x", 9); });
            Throws<InvalidArgumentException>([&] { map.Rehash(0); });
            Throws<OverflowException>([&] { map.Rehash(max); });
            CHECK(map.Size() == 0 && map.BucketCount() == 1 && map.RehashCount() == 0);
        }},
        {"Исключение при создании узла перед расширением", [] {
            HashMap<MoveFailure> map(1);
            Throws<std::runtime_error>([&] { map.Insert("x", MoveFailure{}); });
            CHECK(map.Size() == 0 && map.BucketCount() == 1 && map.RehashCount() == 0);
        }},
        {"Случайные операции против std::unordered_map", [] {
            std::mt19937 rng(2026);
            HashMap<int> map(4);
            std::unordered_map<std::string, int> expected;
            for (int i = 0; i < 12000; ++i) {
                auto key = std::to_string(rng() % 600);
                switch (rng() % 5) {
                    case 0: CHECK(map.Insert(key, i) == expected.emplace(key, i).second); break;
                    case 1: CHECK(map.TryRemove(key) == (expected.erase(key) != 0)); break;
                    case 2: if (auto* value = map.Find(key)) *value = expected.at(key) = i; break;
                    case 3: CHECK(map.ContainsKey(key) == (expected.count(key) != 0)); break;
                    default: if (i % 19 == 0) map.Rehash(1 + rng() % 1000); break;
                }
                CHECK(map.Size() == expected.size());
                if (i % 71 == 0) {
                    std::size_t visits = 0;
                    map.ForEach([&](const auto& k, const auto& v) {
                        CHECK(expected.at(k) == v);
                        ++visits;
                    });
                    CHECK(visits == expected.size());
                }
            }
        }}
    });
}
