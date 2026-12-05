#include "Test.h"
#include "HashMap.h"
#include "IDictionary.h"

#include <limits>
#include <memory>
#include <type_traits>

int main() {
    return Run({
        {"Операции через IDictionary", [] {
            HashMap<int> map;
            IDictionary<std::string, int>& dictionary = map;
            const auto& view = dictionary;
            static_assert(std::is_abstract_v<IDictionary<std::string, int>>);
            static_assert(std::is_same_v<decltype(view.Get("a")), const int&>);
            CHECK(view.GetCount() == 0 && !view.ContainsKey("a"));
            Throws<InvalidArgumentException>([&] { dictionary.Get("a"); });
            Throws<InvalidArgumentException>([&] { view.Get("a"); });
            Throws<InvalidArgumentException>([&] { dictionary.Remove("a"); });
            CHECK(!map.TryRemove("a"));

            dictionary.Add("a", 3);
            CHECK(view.GetCount() == 1 && view.ContainsKey("a") && view.Get("a") == 3);
            dictionary.Get("a") = 12;
            Throws<InvalidArgumentException>([&] { dictionary.Add("a", 9); });
            CHECK(view.GetCount() == 1 && view.Get("a") == 12);
            dictionary.Remove("a");
            CHECK(view.GetCount() == 0 && !view.ContainsKey("a") && !map.TryRemove("a"));

            dictionary.Add("a", 8);
            CHECK(map.TryRemove("a") && !map.TryRemove("a"));
            CHECK(view.GetCount() == 0 && !view.ContainsKey("a"));
        }},
        {"Вместимость при автоматическом росте и ручной перестройке", [] {
            HashMap<int> map(4);
            IDictionary<std::string, int>& dictionary = map;
            CHECK(dictionary.GetCapacity() == 3 && map.BucketCount() == 4);
            for (int i = 0; i < 3; ++i) dictionary.Add(std::to_string(i), i);
            CHECK(dictionary.GetCount() == 3 && map.RehashCount() == 0);
            dictionary.Add("3", 3);
            CHECK(dictionary.GetCapacity() == 6 && map.BucketCount() == 8 && map.RehashCount() == 1);

            map.Rehash(2);
            CHECK(dictionary.GetCapacity() == 4 && dictionary.GetCount() == 4 && map.BucketCount() == 2);
            dictionary.Add("4", 4);
            CHECK(dictionary.GetCapacity() == 6 && dictionary.GetCount() == 5 && map.RehashCount() == 3);
            for (int i = 0; i < 5; ++i) CHECK(dictionary.Get(std::to_string(i)) == i);
            map.Rehash(16);
            CHECK(dictionary.GetCapacity() == 12 && map.BucketCount() == 16);
        }},
        {"Вместимость без авторехеширования", [] {
            HashMap<int> map(1, false);
            IDictionary<std::string, int>& dictionary = map;
            const auto max = std::numeric_limits<std::size_t>::max();
            CHECK(dictionary.GetCapacity() == max);
            for (int i = 0; i < 8; ++i) dictionary.Add(std::to_string(i), i);
            CHECK(dictionary.GetCapacity() == max && dictionary.GetCount() == 8);
            CHECK(map.BucketCount() == 1 && map.RehashCount() == 0);
            map.Rehash(4);
            CHECK(dictionary.GetCapacity() == max && map.BucketCount() == 4);

            HashMap<int> moved(std::move(map));
            CHECK(dictionary.GetCapacity() == 0 && dictionary.GetCount() == 0);
            dictionary.Add("a", 1);
            CHECK(dictionary.GetCapacity() == max && dictionary.Get("a") == 1);
            CHECK(moved.GetCount() == 8);
        }},
        {"Некопируемое значение и уничтожение через IDictionary", [] {
            bool destroyed = false;
            auto destroy = [&](int* value) {
                delete value;
                destroyed = true;
            };
            using Value = std::unique_ptr<int, decltype(destroy)>;
            std::unique_ptr<IDictionary<std::string, Value>> dictionary =
                std::make_unique<HashMap<Value>>();
            dictionary->Add("a", Value(new int(42), destroy));
            const auto& view = *dictionary;
            CHECK(*view.Get("a") == 42 && !destroyed);
            *dictionary->Get("a") = 7;
            CHECK(*view.Get("a") == 7);
            dictionary.reset();
            CHECK(destroyed);
        }}
    });
}
