#ifndef LAB1_TEST_COMMON_H
#define LAB1_TEST_COMMON_H

#include "AVLTree.h"

#include <algorithm>
#include <cstdint>
#include <exception>
#include <iomanip>
#include <iterator>
#include <limits>
#include <locale>
#include <istream>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace TestReport {
inline std::string scenario;
inline std::string input;

// Ошибка проверки не должна попадать в catch ожидаемого runtime_error.
struct Failure : std::exception {
    std::string message;
    explicit Failure(std::string text) : message(std::move(text)) {}
    const char* what() const noexcept override { return message.c_str(); }
};

template <typename T, typename = void>
struct HasOutput : std::false_type {};
template <typename T>
struct HasOutput<T, std::void_t<decltype(std::declval<std::ostream&>() << std::declval<const T&>())>>
    : std::true_type {};
template <typename T, typename = void>
struct HasRange : std::false_type {};
template <typename T>
struct HasRange<T, std::void_t<decltype(std::begin(std::declval<const T&>())),
                             decltype(std::end(std::declval<const T&>()))>> : std::true_type {};
template <typename T, typename = void>
struct HasKey : std::false_type {};
template <typename T>
struct HasKey<T, std::void_t<decltype(std::declval<const T&>().key)>> : std::true_type {};

inline std::string Quote(const std::string& value) {
    std::ostringstream out;
    out << '"';
    for (unsigned char c : value) {
        switch (c) {
        case '\n': out << "\\n"; break;
        case '\r': out << "\\r"; break;
        case '\t': out << "\\t"; break;
        case '\0': out << "\\0"; break;
        case '\\': out << "\\\\"; break;
        case '"': out << "\\\""; break;
        default: out << static_cast<char>(c);
        }
    }
    out << '"';
    return out.str();
}

template <typename T>
std::string Value(const T& value) {
    using U = std::decay_t<T>;
    if constexpr (std::is_same_v<U, bool>) {
        return value ? "истина" : "ложь";
    } else if constexpr (std::is_same_v<U, std::string>) {
        return Quote(value);
    } else if constexpr (std::is_array_v<T> && std::is_same_v<std::remove_extent_t<T>, char>) {
        return Quote(value);
    } else if constexpr (std::is_same_v<U, const char*> || std::is_same_v<U, char*>) {
        return value ? Quote(value) : "пустой указатель";
    } else if constexpr (std::is_same_v<U, std::nullptr_t>) {
        return "пустой указатель";
    } else if constexpr (std::is_enum_v<U>) {
        return std::to_string(static_cast<std::underlying_type_t<U>>(value));
    } else if constexpr (std::is_pointer_v<U> && std::is_function_v<std::remove_pointer_t<U>>) {
        if (!value) return "пустой указатель на функцию";
        std::ostringstream out;
        out << "указатель на функцию 0x" << std::hex << reinterpret_cast<std::uintptr_t>(value);
        return out.str();
    } else if constexpr (HasRange<T>::value) {
        std::string out = "[";
        bool first = true;
        for (const auto& item : value) {
            if (!first) out += ", ";
            first = false;
            out += Value(item);
        }
        return out + "]";
    } else if constexpr (HasOutput<T>::value) {
        std::ostringstream out;
        out.imbue(std::locale::classic());
        out << std::setprecision(std::numeric_limits<long double>::max_digits10) << value;
        return out.str();
    } else if constexpr (HasKey<T>::value) {
        return "ключ: " + Value(value.key);
    } else {
        return "значение без текстового представления";
    }
}

template <typename... Args>
void Input(const Args&... args) {
    input.clear();
    auto append = [&](const auto& item) {
        if (!input.empty()) input += "; ";
        input += Value(item);
    };
    (append(args), ...);
}

[[noreturn]] inline void Fail(const std::string& actual, const std::string& expected,
                             const char* expression, const char* file, int line) {
    throw Failure("Сценарий: " + scenario + "\n"
                  "Что вводилось: " + input + "\n"
                  "Проверка: " + expression + "\n"
                  "Что вывелось: " + actual + "\n"
                  "Что ожидалось: " + expected + "\n"
                  "Место проверки: " + file + ":" + std::to_string(line));
}

template <typename Action>
void Check(Action action, const char* expression, const char* file, int line) {
    try {
        if (!action()) Fail("ложь", "истина", expression, file, line);
    } catch (const Failure&) { throw; }
    catch (const std::exception& error) {
        Fail(std::string("исключение: ") + error.what(), "истина без исключения", expression, file, line);
    } catch (...) {
        Fail("неизвестное исключение", "истина без исключения", expression, file, line);
    }
}

template <typename Actual, typename Expected, typename Compare>
void CompareValues(const Actual& actual, const Expected& expected, Compare compare,
                   const char* relation, const char* expression, const char* file, int line) {
    if (!compare(actual, expected))
        Fail(Value(actual), std::string(relation) + Value(expected), expression, file, line);
}

template <typename Exception, typename Action>
void Expect(Action action, const char* expected, const char* expression, const char* file, int line) {
    try { action(); }
    catch (const Failure&) { throw; }
    catch (const Exception&) { return; }
    catch (const std::exception& error) {
        Fail(std::string("другое исключение: ") + error.what(), expected, expression, file, line);
    } catch (...) { Fail("неизвестное исключение", expected, expression, file, line); }
    Fail("исключения не было", expected, expression, file, line);
}
} // namespace TestReport

#define CHECK(condition) do { \
    TestReport::Check([&] { return static_cast<bool>(condition); }, #condition, __FILE__, __LINE__); \
} while (false)
#define CHECK_COMPARE(actual, expected, op, relation, compare) do { \
    TestReport::Check([&] { \
        TestReport::CompareValues((actual), (expected), compare, \
            relation, #actual " " #op " " #expected, __FILE__, __LINE__); \
        return true; \
    }, #actual " " #op " " #expected, __FILE__, __LINE__); \
} while (false)
#define CHECK_EQUAL(actual, expected) CHECK_COMPARE(actual, expected, ==, "равно ", std::equal_to<>{})
#define CHECK_NOT_EQUAL(actual, expected) CHECK_COMPARE(actual, expected, !=, "не равно ", std::not_equal_to<>{})
#define CHECK_LESS(actual, expected) CHECK_COMPARE(actual, expected, <, "меньше ", std::less<>{})
#define CHECK_GREATER(actual, expected) CHECK_COMPARE(actual, expected, >, "больше ", std::greater<>{})
#define CHECK_AT_LEAST(actual, expected) CHECK_COMPARE(actual, expected, >=, "не меньше ", std::greater_equal<>{})
#define CHECK_AT_MOST(actual, expected) CHECK_COMPARE(actual, expected, <=, "не больше ", std::less_equal<>{})
#define ExpectException(...) TestReport::Expect<std::runtime_error>( \
    (__VA_ARGS__), "исключение std::runtime_error", #__VA_ARGS__, __FILE__, __LINE__)
#define ExpectInvalid(...) TestReport::Expect<InvalidArgumentException>( \
    (__VA_ARGS__), "исключение InvalidArgumentException", #__VA_ARGS__, __FILE__, __LINE__)

struct AVLTreeTestAccess {
    template <typename Node, typename Compare>
    static std::pair<int, std::size_t> CheckNode(
        const Node* node, const Compare& compare,
        const Node* lower = nullptr, const Node* upper = nullptr) {
        if (!node) {
            return {0, 0};
        }
        CHECK(!lower || compare(lower->entry.GetKey(), node->entry.GetKey()));
        CHECK(!upper || compare(node->entry.GetKey(), upper->entry.GetKey()));
        const auto left = CheckNode(node->left.Get(), compare, lower, node);
        const auto right = CheckNode(node->right.Get(), compare, node, upper);
        const int height = 1 + std::max(left.first, right.first);
        CHECK_EQUAL((node->height), (height));
        CHECK_AT_LEAST((left.first - right.first), (-1));
        CHECK_AT_MOST((left.first - right.first), (1));
        return {height, 1 + left.second + right.second};
    }

    template <typename T, typename V>
    static void Check(const AVLTree<T, V>& tree) {
        CHECK_EQUAL((CheckNode(tree.root_.Get(), std::less<T>{}).second), (tree.Size()));
        CHECK_EQUAL((tree.Empty()), ((tree.Size() == 0)));
    }

    template <typename T, typename V>
    static void CheckThread(const AVLTree<T, V>& tree,
                            typename AVLTree<T, V>::Order order) {
        const auto* next = tree.threadFirst_;
        std::size_t count = 0;
        auto check = [&](const auto& node) {
            if (tree.IsThreaded()) {
                CHECK_EQUAL((next), (&node));
                next = node.next;
            } else {
                CHECK_EQUAL((node.next), (nullptr));
            }
            ++count;
        };
        tree.ForEachNode(order, check);
        CHECK_EQUAL((next), (nullptr));
        CHECK_EQUAL((count), (tree.Size()));
    }

    template <typename T, typename V>
    static const T& Root(const AVLTree<T, V>& tree) {
        CHECK(tree.root_);
        return tree.root_->entry.GetKey();
    }
};

struct Record {
    int key;
    std::string text;
};

inline bool operator<(const Record& a, const Record& b) { return a.key > b.key; }

inline std::ostream& operator<<(std::ostream& stream, const Record& value) {
    return stream << value.key << ' ' << std::quoted(value.text);
}

inline std::istream& operator>>(std::istream& stream, Record& value) {
    return stream >> value.key >> std::quoted(value.text);
}

struct Tracked {
    static inline int alive = 0;
    static inline bool throwOnCopy = false;
    static inline int* comparisonsRemaining = nullptr;
    static inline int copiesBeforeThrow = -1;
    int key;

    explicit Tracked(int key) : key(key) { ++alive; }
    Tracked(const Tracked& other) : key(other.key) {
        if (throwOnCopy || copiesBeforeThrow == 0) {
            throw std::runtime_error("Ошибка копирования");
        }
        if (copiesBeforeThrow > 0) {
            --copiesBeforeThrow;
        }
        ++alive;
    }
    Tracked(Tracked&& other) noexcept : key(other.key) { ++alive; }
    Tracked& operator=(const Tracked&) = delete;
    Tracked& operator=(Tracked&&) = delete;
    ~Tracked() { --alive; }
};

inline bool operator<(const Tracked& a, const Tracked& b) {
    if (Tracked::comparisonsRemaining) {
        if (*Tracked::comparisonsRemaining == 0) throw std::runtime_error("Ошибка сравнения при слиянии");
        --*Tracked::comparisonsRemaining;
    }
    return a.key < b.key;
}
struct ThrowingKey {
    int key;
    static inline int* remaining = nullptr;
    ThrowingKey(int value) : key(value) {}
    friend bool operator<(const ThrowingKey& a, const ThrowingKey& b) {
        if (remaining) {
            if (*remaining == 0) throw std::runtime_error("Ошибка сравнения ключей");
            --*remaining;
        }
        return a.key < b.key;
    }
};

using Order = AVLTree<int, int>::Order;

inline AVLTree<int, int> MakeTraversalTree() {
    AVLTree<int, int> tree;
    for (int value : {4, 2, 6, 1, 3, 5, 7}) {
        CHECK(tree.Insert(value));
    }
    return tree;
}

inline std::vector<int> Values(const AVLTree<int, int>& tree, Order order = Order::LKP) {
    std::vector<int> values;
    tree.Traverse(order, [&](const auto& value) {
        static_assert(std::is_same_v<decltype(value), const int&>);
        values.push_back(value);
    });
    return values;
}

template <typename T, typename V>
AVLTree<T, V> RoundTrip(const AVLTree<T, V>& source,
                             const std::string& format = "{К}(Л)[П]") {
    const std::string text = source.ToString(format);
    TestReport::Input("Строка для восстановления", text, "формат", format);
    auto restored = AVLTree<T, V>::FromString(text, format);
    CHECK_EQUAL((restored.Size()), (source.Size()));
    CHECK(source.ContainsSubtree(restored));
    CHECK(restored.ContainsSubtree(source));
    CHECK_EQUAL((restored.ToString(format)), (text));
    AVLTreeTestAccess::Check(source);
    AVLTreeTestAccess::Check(restored);
    return restored;
}

inline void CheckAllThreads(AVLTree<int, int>& tree) {
    using Order = typename AVLTree<int, int>::Order;
    const std::string original = tree.ToString();
    for (Order order : {Order::KLP, Order::KPL, Order::LKP, Order::LPK, Order::PKL, Order::PLK}) {
        TestReport::Input("Дерево", original, "порядок прошивки", order);
        std::vector<int> expected;
        tree.Traverse(order, [&](int value) { expected.push_back(value); });
        for (int repeat = 0; repeat < 2; ++repeat) {
            tree.Thread(order);
            CHECK(tree.IsThreaded());
            AVLTreeTestAccess::CheckThread(tree, order);
            std::vector<int> actual;
            const auto& view = tree;
            view.TraverseThreaded([&](const int& value) {
                CHECK_LESS((actual.size()), (tree.Size())); // Detect cycles without hanging.
                actual.push_back(value);
            });
            CHECK_EQUAL((actual), (expected));
            CHECK_EQUAL((tree.ToString()), (original));
            AVLTreeTestAccess::Check(tree);
        }
    }
}

#endif
