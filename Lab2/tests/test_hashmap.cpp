#include "Test.h"
#include "HashMap.h"

#include <memory>
#include <type_traits>

int main() {
    return Run({
        {"FNV-1a", [] {
            CHECK(HashString("") == 0xcbf29ce484222325ULL);
            CHECK(HashString("a") == 0xaf63dc4c8601ec8cULL);
            CHECK(HashString("foobar") == 0x85944171f73967e8ULL);
            CHECK(HashString(std::string(1, static_cast<char>(0xff))) == 0xaf64724c8602eb6eULL);
        }},
        {"Пустая таблица", [] {
            HashMap<int> map;
            const auto& view = map;
            CHECK(view.Size() == 0 && view.LoadFactor() == 0);
            CHECK(view.NonEmptyBucketCount() == 0 && view.MaxChainLength() == 0);
            CHECK(view.CollisionCount() == 0 && view.Find("") == nullptr);
            CHECK(!map.TryRemove("") && !view.ContainsKey(""));
            Throws<InvalidArgumentException>([&] { view.Get("missing"); });
            Throws<InvalidArgumentException>([&] { map.Remove("missing"); });
            view.ForEach([](const auto&, const auto&) { CHECK(false); });
        }},
        {"Добавление, дубликат и изменение", [] {
            HashMap<int> map;
            map.Add("", 3);
            CHECK(!map.Insert("", 9));
            Throws<InvalidArgumentException>([&] { map.Add("", 9); });
            CHECK(map.Get("") == 3 && map.GetCount() == 1);
            map.Get("") = 12;
            const auto& view = map;
            static_assert(std::is_same_v<decltype(view.Find("")), const int*>);
            CHECK(view.Get("") == 12 && view.ContainsKey(""));
            map.Remove("");
            map.Add("", 8);
            CHECK(map.Get("") == 8);
        }},
        {"Первый, средний и последний узлы цепочки", [] {
            HashMap<int> map(1, false);
            for (int i = 0; i < 7; ++i) map.Add(std::to_string(i), i);
            CHECK(map.MaxChainLength() == 7 && map.CollisionCount() == 6);
            CHECK(map.TryRemove("6") && map.TryRemove("3") && map.TryRemove("0"));
            CHECK(!map.TryRemove("0"));
            for (int i : {1, 2, 4, 5}) CHECK(map.Get(std::to_string(i)) == i);
            CHECK(map.BucketCount() == 1 && map.MaxChainLength() == 4);
            CHECK(map.Insert("3", 33) && map.Get("3") == 33);
        }},
        {"Длинная цепочка и её уничтожение", [] {
            HashMap<int> map(1, false);
            constexpr int count = 10000;
            for (int i = 0; i < count; ++i) map.Add(std::to_string(i), i);
            CHECK(map.CollisionCount() == count - 1 && map.NonEmptyBucketCount() == 1);
            CHECK(map.MaxChainLength() == count && map.Get("0") == 0);
            int visits = 0;
            map.ForEach([&](const std::string& key, const int& value) {
                CHECK(std::to_string(value) == key);
                ++visits;
            });
            CHECK(visits == count);
        }},
        {"Перемещение таблицы с некопируемым значением", [] {
            HashMap<std::unique_ptr<int>> first(2, true);
            first.Add("a", std::make_unique<int>(42));
            auto* address = first.Find("a");
            HashMap<std::unique_ptr<int>> second(std::move(first));
            CHECK(first.Size() == 0 && first.BucketCount() == 0 && !first.Find("a"));
            first.Add("b", std::make_unique<int>(5));
            CHECK(*first.Get("b") == 5);
            first = std::move(second);
            CHECK(!first.Find("b") && first.Find("a") == address && *first.Get("a") == 42);
            CHECK(second.Size() == 0 && second.RehashCount() == 0 && !second.TryRemove("a"));
            auto& alias = first;
            first = std::move(alias);
            CHECK(first.Find("a") == address);
        }}
    });
}
