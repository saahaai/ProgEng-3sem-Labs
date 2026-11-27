#ifndef LAB1_AVL_TREE_H
#define LAB1_AVL_TREE_H

#include "UnqPtr.h"
#include "TreeIterators.h"

#include <cstddef>
#include <cctype>
#include <charconv>
#include <cmath>
#include <functional>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>

template <typename T, typename = void>
struct IsOrderedKey : std::false_type {};
template <typename T>
struct IsOrderedKey<T, std::void_t<decltype(std::declval<const T&>() < std::declval<const T&>())>>
    : std::is_convertible<decltype(std::declval<const T&>() < std::declval<const T&>()), bool> {};

template <typename Key, typename Value>
class AVLTree {
public:
    static_assert(IsOrderedKey<Key>::value, "AVLTree: ключ должен поддерживать сравнение const Key& < const Key& с результатом bool");
    using Order = TreeOrder;
    class Entry {
        friend class AVLTree;
        const Key key;
        Value value;
    public:
        const Key& GetKey() const noexcept { return key; }
        const Value& GetValue() const noexcept { return value; }
        Value& GetValue() noexcept { return value; }
        template <typename K, typename V>
        Entry(K&& key, V&& value) : key(std::forward<K>(key)), value(std::forward<V>(value)) {}
    };

private:
    friend struct AVLTreeTestAccess;

public:
    class Node;
private:
    class ParentPair {
        friend class AVLTree;
        friend class Node;
        UnqPtr<Node> node;
        UnqPtr<Key> parent;
        ParentPair* left = nullptr;
        ParentPair* right = nullptr;
        UnqPtr<ParentPair> next;

    public:
        ParentPair() = default;
        ~ParentPair() {
            while (next) {
                auto removed = std::move(next);
                next = std::move(removed->next);
            }
        }
    };

public:
    class Node {
        friend class AVLTree;
        friend struct AVLTreeTestAccess;
        Entry entry;
        int height = 1;
        Node* next = nullptr;
        UnqPtr<Node> left;
        UnqPtr<Node> right;

        static void WriteNode(const UnqPtr<Node>& node, const std::string& format, std::string& text) {
            if (!node) {
                text += '#';
                return;
            }
            text += '@';
            for (char symbol : format) {
                if (symbol == 'K') {
                    const std::string key = WriteValue(node->entry.key);
                    const std::string value = WriteValue(node->entry.value);
                    text += std::to_string(key.size()) + ':' + key + '='
                          + std::to_string(value.size()) + ':' + value;
                } else if (symbol == 'L') {
                    WriteNode(node->left, format, text);
                } else if (symbol == 'P') {
                    WriteNode(node->right, format, text);
                } else {
                    text += symbol;
                }
            }
        }

        static UnqPtr<Node> ReadNode(const std::string& text, std::size_t& position,
                                     const std::string& format, std::size_t& size, int depth = 0) {
            if (depth > 2 * std::numeric_limits<std::size_t>::digits) {
                throw InvalidArgumentException("AVLTree: глубина дерева превышает допустимый предел для AVL");
            }
            if (position == text.size()) {
                throw InvalidArgumentException("AVLTree: отсутствует запись узла или пустого поддерева");
            }
            const char marker = text[position++];
            if (marker == '#') {
                return {};
            }
            if (marker != '@') {
                throw InvalidArgumentException("AVLTree: некорректный маркер узла: ожидался @ или #");
            }
            UnqPtr<Node> node, left, right;
            for (char symbol : format) {
                if (symbol == 'K') {
                    auto key = ReadValue<Key>(text, position);
                    CheckKey(key);
                    if (position == text.size() || text[position++] != '=')
                        throw InvalidArgumentException("AVLTree: между ключом и значением ожидался =");
                    auto value = ReadValue<Value>(text, position);
                    node = MakeUnq<Node>(std::move(key), std::move(value));
                } else if (symbol == 'L') {
                    left = ReadNode(text, position, format, size, depth + 1);
                } else if (symbol == 'P') {
                    right = ReadNode(text, position, format, size, depth + 1);
                } else if (position == text.size() || text[position++] != symbol) {
                    throw InvalidArgumentException("AVLTree: разделитель не соответствует формату");
                }
            }
            node->left = std::move(left);
            node->right = std::move(right);
            UpdateHeight(*node);
            if (BalanceFactor(*node) < -1 || BalanceFactor(*node) > 1) {
                throw InvalidArgumentException("AVLTree: нарушен баланс AVL-дерева");
            }
            ++size;
            return node;
        }

        static void CheckBST(const UnqPtr<Node>& node, const UnqPtr<Node>& lower = nullptr,
                      const UnqPtr<Node>& upper = nullptr) {
            if (!node) {
                return;
            }
            if ((lower && !(lower->entry.key < node->entry.key))
                || (upper && !(node->entry.key < upper->entry.key))) {
                throw InvalidArgumentException("AVLTree: нарушен порядок дерева поиска или обнаружен повторяющийся ключ");
            }
            CheckBST(node->left, lower, node);
            CheckBST(node->right, node, upper);
        }

        static UnqPtr<Node> BuildParentPairs(ParentPair* pair, std::size_t& size, int depth = 0) {
            if (!pair) {
                return {};
            }
            if (depth > 2 * std::numeric_limits<std::size_t>::digits) {
                throw InvalidArgumentException("AVLTree: глубина дерева превышает допустимый предел для AVL");
            }
            auto node = std::move(pair->node);
            node->left = BuildParentPairs(pair->left, size, depth + 1);
            node->right = BuildParentPairs(pair->right, size, depth + 1);
            UpdateHeight(*node);
            if (BalanceFactor(*node) < -1 || BalanceFactor(*node) > 1) {
                throw InvalidArgumentException("AVLTree: нарушен баланс AVL-дерева");
            }
            ++size;
            return node;
        }

        static const UnqPtr<Node>& FindNode(const UnqPtr<Node>& node, const Key& value) {
            if (!node) {
                return node;
            }
            if (value < node->entry.key) {
                return FindNode(node->left, value);
            }
            if (node->entry.key < value) {
                return FindNode(node->right, value);
            }
            return node;
        }


        static UnqPtr<Node> CloneNode(const UnqPtr<Node>& node, std::size_t& size) {
            if (!node) {
                return {};
            }
            auto copy = MakeUnq<Node>(node->entry.key, node->entry.value);
            copy->left = CloneNode(node->left, size);
            copy->right = CloneNode(node->right, size);
            copy->height = node->height;
            ++size;
            return copy;
        }

        static bool SameSubtree(const UnqPtr<Node>& first, const UnqPtr<Node>& second) {
            if (!first || !second) {
                return !first && !second;
            }
            return !(first->entry.key < second->entry.key)
                && !(second->entry.key < first->entry.key)
                && SameSubtree(first->left, second->left)
                && SameSubtree(first->right, second->right);
        }

        static int Height(const UnqPtr<Node>& node) noexcept {
            return node ? node->height : 0;
        }

        static void UpdateHeight(Node& node) noexcept {
            const int left = Height(node.left);
            const int right = Height(node.right);
            node.height = 1 + (left > right ? left : right);
        }

        static int BalanceFactor(const Node& node) noexcept {
            return Height(node.left) - Height(node.right);
        }

        static void RotateLeft(UnqPtr<Node>& root) noexcept {
            auto next = std::move(root->right);
            root->right = std::move(next->left);
            UpdateHeight(*root);
            next->left = std::move(root);
            UpdateHeight(*next);
            root = std::move(next);
        }

        static void RotateRight(UnqPtr<Node>& root) noexcept {
            auto next = std::move(root->left);
            root->left = std::move(next->right);
            UpdateHeight(*root);
            next->right = std::move(root);
            UpdateHeight(*next);
            root = std::move(next);
        }

        static void Balance(UnqPtr<Node>& node) noexcept {
            UpdateHeight(*node);
            if (BalanceFactor(*node) > 1) {
                if (BalanceFactor(*node->left) < 0) {
                    RotateLeft(node->left);
                }
                RotateRight(node);
            } else if (BalanceFactor(*node) < -1) {
                if (BalanceFactor(*node->right) > 0) {
                    RotateRight(node->right);
                }
                RotateLeft(node);
            }
        }

        template <typename K, typename V>
        static bool InsertNode(UnqPtr<Node>& node, K&& key, V&& value, AVLTree& owner) {
            if (!node) {
                auto inserted = MakeUnq<Node>(std::forward<K>(key), std::forward<V>(value));
                owner.ClearThread();
                node = std::move(inserted);
                ++owner.size_;
                return true;
            }
            bool inserted;
            if (key < node->entry.key) {
                inserted = InsertNode(node->left, std::forward<K>(key), std::forward<V>(value), owner);
            } else if (node->entry.key < key) {
                inserted = InsertNode(node->right, std::forward<K>(key), std::forward<V>(value), owner);
            } else {
                return false;
            }
            if (inserted) {
                Balance(node);
            }
            return inserted;
        }

        static UnqPtr<Node> ExtractMin(UnqPtr<Node>& node) noexcept {
            if (!node->left) {
                auto minimum = std::move(node);
                node = std::move(minimum->right);
                return minimum;
            }
            auto minimum = ExtractMin(node->left);
            Balance(node);
            return minimum;
        }

        static bool RemoveNode(UnqPtr<Node>& node, const Key& value, AVLTree& owner) {
            if (!node) {
                return false;
            }
            if (value < node->entry.key) {
                if (!RemoveNode(node->left, value, owner)) {
                    return false;
                }
            } else if (node->entry.key < value) {
                if (!RemoveNode(node->right, value, owner)) {
                    return false;
                }
            } else {
                owner.ClearThread();
                auto removed = std::move(node);
                if (!removed->left) {
                    node = std::move(removed->right);
                } else if (!removed->right) {
                    node = std::move(removed->left);
                } else {
                    node = ExtractMin(removed->right);
                    node->left = std::move(removed->left);
                    node->right = std::move(removed->right);
                }
                --owner.size_;
            }
            if (node) {
                Balance(node);
            }
            return true;
        }

    public:
        template <typename K, typename V>
        Node(K&& key, V&& value) : entry(std::forward<K>(key), std::forward<V>(value)) {}
        const Entry& GetEntry() const noexcept { return entry; }
        const Node* GetLeft() const noexcept { return left.Get(); }
        const Node* GetRight() const noexcept { return right.Get(); }
    };

private:
    UnqPtr<Node> root_;
    std::size_t size_ = 0;
    Node* threadFirst_ = nullptr;
    bool threaded_ = false;

    static void CheckKey(const Key& value) {
        if constexpr (std::is_floating_point_v<Key>) {
            if (std::isnan(value)) throw InvalidArgumentException("AVLTree: NaN недопустим в качестве ключа");
        }
    }

    static void CheckTextType() {
        if constexpr ((std::is_pointer_v<Key> && std::is_function_v<std::remove_pointer_t<Key>>)
                      || (std::is_pointer_v<Value> && std::is_function_v<std::remove_pointer_t<Value>>)) {
            throw InvalidArgumentException("AVLTree: текстовое сохранение и чтение указателей на функции не поддерживается");
        }
    }

    template <typename Visitor>
    static decltype(auto) Visit(Visitor& visit, const Node& node) {
        if constexpr (std::is_invocable_v<Visitor&, const Key&, const Value&>)
            return std::invoke(visit, node.entry.key, node.entry.value);
        else
            return std::invoke(visit, static_cast<const Value&>(node.entry.value));
    }

    void ClearThread() noexcept {
        while (threadFirst_) {
            Node* node = threadFirst_;
            threadFirst_ = node->next;
            node->next = nullptr;
        }
        threaded_ = false;
    }

    static void CheckOrder(Order order) {
        if (order < Order::KLP || order > Order::PLK) {
            throw InvalidArgumentException("AVLTree: недопустимый порядок обхода");
        }
    }

    static std::string ParseFormat(const std::string& format) {
        std::string parsed;
        bool seen[3] = {};
        for (std::size_t position = 0; position < format.size();) {
            char symbol = format[position];
            std::size_t width = 1;
            if (format.compare(position, 2, "К") == 0) {
                symbol = 'K';
                width = 2;
            } else if (format.compare(position, 2, "Л") == 0) {
                symbol = 'L';
                width = 2;
            } else if (format.compare(position, 2, "П") == 0) {
                symbol = 'P';
                width = 2;
            }
            const int field = symbol == 'K' ? 0 : symbol == 'L' ? 1 : symbol == 'P' ? 2 : -1;
            if (field >= 0) {
                if (seen[field]) {
                    throw InvalidArgumentException("AVLTree: поле формата указано повторно");
                }
                seen[field] = true;
            }
            parsed += symbol;
            position += width;
        }
        if (!seen[0] || !seen[1] || !seen[2]) {
            throw InvalidArgumentException("AVLTree: формат должен содержать К, Л и П ровно по одному разу");
        }
        return parsed;
    }

    template <typename T>
    static std::string WriteValue(const T& value) {
        if constexpr (std::is_pointer_v<T> && std::is_function_v<std::remove_pointer_t<T>>) {
            throw InvalidArgumentException("AVLTree: текстовое сохранение и чтение указателей на функции не поддерживается");
        } else if constexpr (std::is_same_v<T, std::string>) {
            return value;
        } else {
            std::ostringstream stream;
            stream.imbue(std::locale::classic());
            stream << std::setprecision(std::numeric_limits<long double>::max_digits10);
            if constexpr (std::is_floating_point_v<T>) {
                stream << std::setprecision(std::numeric_limits<T>::max_digits10);
            }
            if (!(stream << value)) {
                throw InvalidArgumentException("AVLTree: не удалось записать значение");
            }
            return stream.str();
        }
    }

    template <typename T>
    static T ReadValue(const std::string& text, std::size_t& position) {
        const std::size_t start = position;
        std::size_t length = 0;
        while (position < text.size() && text[position] >= '0' && text[position] <= '9') {
            const unsigned digit = text[position++] - '0';
            if (length > (std::numeric_limits<std::size_t>::max() - digit) / 10) {
                throw InvalidArgumentException("AVLTree: переполнение при чтении длины значения");
            }
            length = length * 10 + digit;
        }
        if (position == start || position == text.size() || text[position++] != ':'
            || length > text.size() - position) {
            throw InvalidArgumentException("AVLTree: некорректная длина значения");
        }
        const std::string payload = text.substr(position, length);
        position += length;
        if constexpr (std::is_pointer_v<T> && std::is_function_v<std::remove_pointer_t<T>>) {
            throw InvalidArgumentException("AVLTree: текстовое сохранение и чтение указателей на функции не поддерживается");
        } else if constexpr (std::is_same_v<T, std::string>) {
            return payload;
        } else if constexpr (std::is_floating_point_v<T>) {
            T value{};
            const auto parsed = std::from_chars(payload.data(), payload.data() + payload.size(), value);
            if (parsed.ec != std::errc{} || parsed.ptr != payload.data() + payload.size()) {
                throw InvalidArgumentException("AVLTree: некорректное вещественное число");
            }
            return value;
        } else {
            std::istringstream stream(payload);
            stream.imbue(std::locale::classic());
            T value{};
            if (!(stream >> value)) {
                throw InvalidArgumentException("AVLTree: не удалось прочитать значение");
            }
            stream >> std::ws;
            if (!stream.eof()) {
                throw InvalidArgumentException("AVLTree: после значения обнаружены лишние символы");
            }
            return value;
        }
    }

    const UnqPtr<Node>& FindNode(const Key& value) const {
        CheckKey(value);
        return Node::FindNode(root_, value);
    }


    template <typename Visitor>
    void ForEachNode(Order order, Visitor&& visit) const {
        CheckOrder(order);
        auto walk = [&](auto first, auto last) {
            for (; first != last; ++first) std::invoke(visit, *first.GetNode());
        };
        switch (order) {
        case Order::KLP: walk(begin<Order::KLP>(), end<Order::KLP>()); break;
        case Order::KPL: walk(begin<Order::KPL>(), end<Order::KPL>()); break;
        case Order::LKP: walk(begin<Order::LKP>(), end<Order::LKP>()); break;
        case Order::LPK: walk(begin<Order::LPK>(), end<Order::LPK>()); break;
        case Order::PKL: walk(begin<Order::PKL>(), end<Order::PKL>()); break;
        case Order::PLK: walk(begin<Order::PLK>(), end<Order::PLK>()); break;
        }
    }

public:
    AVLTree() = default;

    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;

    AVLTree(AVLTree&& other) noexcept
        : root_(std::move(other.root_)),
          size_(std::exchange(other.size_, 0)),
          threadFirst_(std::exchange(other.threadFirst_, nullptr)),
          threaded_(std::exchange(other.threaded_, false)) {}

    AVLTree& operator=(AVLTree&& other) noexcept {
        if (this != &other) {
            ClearThread();
            root_.Reset();
            size_ = 0;
            root_ = std::move(other.root_);
            size_ = std::exchange(other.size_, 0);
            threadFirst_ = std::exchange(other.threadFirst_, nullptr);
            threaded_ = std::exchange(other.threaded_, false);
        }
        return *this;
    }

    template <typename V>
    bool Insert(const Key& key, V&& value) {
        CheckKey(key);
        return Node::InsertNode(root_, key, std::forward<V>(value), *this);
    }
    template <typename V>
    bool Insert(Key&& key, V&& value) {
        CheckKey(key);
        return Node::InsertNode(root_, std::move(key), std::forward<V>(value), *this);
    }

    template <typename T = Value, std::enable_if_t<std::is_same_v<Key, T>, int> = 0>
    bool Insert(const Key& value) { return Insert(value, value); }

    const Value* Find(const Key& key) const {
        const auto& node = FindNode(key);
        return node ? &node->entry.value : nullptr;
    }

    Value* Find(const Key& key) {
        return const_cast<Value*>(static_cast<const AVLTree&>(*this).Find(key));
    }

    AVLTree Clone() const {
        AVLTree result;
        result.root_ = Node::CloneNode(root_, result.size_);
        return result;
    }

    template <Order O> using Iterator = TreeIterator<Node, Entry, O>;
    using KLPIterator = Iterator<Order::KLP>;
    using KPLIterator = Iterator<Order::KPL>;
    using LKPIterator = Iterator<Order::LKP>;
    using LPKIterator = Iterator<Order::LPK>;
    using PKLIterator = Iterator<Order::PKL>;
    using PLKIterator = Iterator<Order::PLK>;

    template <Order O = Order::LKP> Iterator<O> begin() const {
        return Iterator<O>(DepthFirstTraversal<Node, O>(root_.Get()));
    }

    template <Order O = Order::LKP> Iterator<O> end() const {
        return Iterator<O>();
    }

    bool Contains(const Key& value) const {
        return static_cast<bool>(FindNode(value));
    }

    bool Remove(const Key& value) {
        CheckKey(value);
        return Node::RemoveNode(root_, value, *this);
    }
    std::size_t Size() const noexcept {
        return size_;
    }

    bool Empty() const noexcept {
        return size_ == 0;
    }

    std::string ToString(const std::string& format = "{К}(Л)[П]") const {
        CheckTextType();
        const std::string parsed = ParseFormat(format);
        std::string text;
        Node::WriteNode(root_, parsed, text);
        return text;
    }

    static AVLTree FromString(const std::string& text, const std::string& format = "{К}(Л)[П]") {
        CheckTextType();
        const std::string parsed = ParseFormat(format);
        AVLTree result;
        std::size_t position = 0;
        result.root_ = Node::ReadNode(text, position, parsed, result.size_);
        if (position != text.size()) {
            throw InvalidArgumentException("AVLTree: после записи дерева обнаружены лишние символы");
        }
        Node::CheckBST(result.root_);
        return result;
    }

    static AVLTree FromParentPairs(const std::string& text) {
        CheckTextType();
        AVLTree result;
        UnqPtr<ParentPair> pairs;
        std::size_t position = 0;
        std::size_t count = 0;
        while (position < text.size()) {
            if (std::isspace(static_cast<unsigned char>(text[position]))) {
                ++position;
                continue;
            }
            if (text[position++] != '(') {
                throw InvalidArgumentException("AVLTree: ожидалась пара «узел–родитель», начинающаяся с (");
            }
            auto pair = MakeUnq<ParentPair>();
            auto key = ReadValue<Key>(text, position);
            result.CheckKey(key);
            if (position == text.size() || text[position++] != '=')
                throw InvalidArgumentException("AVLTree: между ключом и значением ожидался =");
            auto value = ReadValue<Value>(text, position);
            pair->node = MakeUnq<Node>(std::move(key), std::move(value));
            if (position == text.size() || text[position++] != ',') {
                throw InvalidArgumentException("AVLTree: между узлом и родителем отсутствует запятая");
            }
            if (position < text.size() && text[position] == '#') {
                ++position;
            } else {
                pair->parent = MakeUnq<Key>(ReadValue<Key>(text, position));
                result.CheckKey(*pair->parent);
            }
            if (position == text.size() || text[position++] != ')') {
                throw InvalidArgumentException("AVLTree: незавершённая пара «узел–родитель»: ожидалась )");
            }
            pair->next = std::move(pairs);
            pairs = std::move(pair);
            ++count;
        }

        ParentPair* root = nullptr;
        for (auto* pair = pairs.Get(); pair; pair = pair->next.Get()) {
            if (!pair->parent) {
                if (root) {
                    throw InvalidArgumentException("AVLTree: обнаружено несколько корней");
                }
                root = pair;
            }
            for (auto* other = pair->next.Get(); other; other = other->next.Get()) {
                if (!(pair->node->entry.key < other->node->entry.key)
                    && !(other->node->entry.key < pair->node->entry.key)) {
                    throw InvalidArgumentException("AVLTree: обнаружен узел с повторяющимся ключом");
                }
            }
        }
        if (pairs && !root) {
            throw InvalidArgumentException("AVLTree: корень дерева не указан");
        }
        for (auto* pair = pairs.Get(); pair; pair = pair->next.Get()) {
            if (!pair->parent) {
                continue;
            }
            ParentPair* parent = pairs.Get();
            while (parent && ((*pair->parent < parent->node->entry.key)
                              || (parent->node->entry.key < *pair->parent))) {
                parent = parent->next.Get();
            }
            if (!parent || parent == pair) {
                throw InvalidArgumentException("AVLTree: родитель не найден или узел ссылается на самого себя");
            }
            ParentPair*& child = (pair->node->entry.key < parent->node->entry.key)
                ? parent->left : parent->right;
            if (child) {
                throw InvalidArgumentException("AVLTree: на одной стороне родителя указано несколько потомков");
            }
            child = pair;
        }
        result.root_ = Node::BuildParentPairs(root, result.size_);
        if (result.size_ != count) {
            throw InvalidArgumentException("AVLTree: обнаружены несвязанные узлы или цикл родительских связей");
        }
        Node::CheckBST(result.root_);
        return result;
    }

    AVLTree ExtractSubtree(const Key& rootValue) const {
        AVLTree result;
        result.root_ = Node::CloneNode(FindNode(rootValue), result.size_);
        return result;
    }

    bool ContainsSubtree(const AVLTree& subtree) const {
        if (!subtree.root_) {
            return true;
        }
        return Node::SameSubtree(FindNode(subtree.root_->entry.key), subtree.root_);
    }

    const Node* GetRoot() const noexcept { return root_.Get(); }

    template <typename Strategy> using CustomIterator = TraversalIterator<Node, Entry, Strategy>;
    template <typename Strategy> CustomIterator<Strategy> Iterate(Strategy strategy) const {
        return CustomIterator<Strategy>(std::move(strategy));
    }

    template <typename Visitor>
    void Traverse(Order order, Visitor&& visit) const {
        ForEachNode(order, [&](const Node& node) { Visit(visit, node); });
    }
    template <typename Strategy, typename Visitor,
              std::enable_if_t<!std::is_same_v<std::decay_t<Strategy>, Order>, int> = 0>
    void Traverse(Strategy strategy, Visitor&& visit) const {
        auto iterator = Iterate(std::move(strategy));
        while (iterator.GetNode()) { Visit(visit, *iterator.GetNode()); ++iterator; }
    }

    template <typename Visitor>
    void TraverseStructure(Visitor&& visit) const {
        for (auto iterator = begin<Order::KLP>(); iterator != end<Order::KLP>(); ++iterator) {
            const auto& entry = *iterator;
            if constexpr (std::is_invocable_v<Visitor&, const Key&, const Value&, std::size_t, char>)
                std::invoke(visit, entry.GetKey(), entry.GetValue(), iterator.GetDepth(), iterator.GetSide());
            else
                std::invoke(visit, entry.GetValue(), iterator.GetDepth(), iterator.GetSide());
        }
    }

    void Thread(Order order = Order::LKP) {
        CheckOrder(order);
        ClearThread();
        Node* previous = nullptr;
        ForEachNode(order, [&](const Node& view) {
            auto* node = const_cast<Node*>(&view);
            if (previous) previous->next = node;
            else threadFirst_ = node;
            previous = node;
        });
        threaded_ = true;
    }

    bool IsThreaded() const noexcept { return threaded_; }

    template <typename Visitor>
    void TraverseThreaded(Visitor&& visit) const {
        if (!threaded_) {
            throw InvalidArgumentException("AVLTree: прошивка не создана или сброшена после изменения дерева");
        }
        for (const Node* node = threadFirst_; node; node = node->next) {
            Visit(visit, *node);
        }
    }

    AVLTree Merge(const AVLTree& other) const {
        AVLTree result;
        auto insert = [&](const Key& key, const Value& value) { result.Insert(key, value); };
        Traverse(Order::LKP, insert);
        other.Traverse(Order::LKP, insert);
        return result;
    }

    template <typename Function, typename Traversal = Order>
    AVLTree Map(Function&& transform, Traversal traversal = Order::LKP) const {
        AVLTree result;
        Traverse(traversal, [&](const Key& key, const Value& value) {
            result.Insert(key, std::invoke(transform, value));
        });
        return result;
    }

    template <typename Predicate, typename Traversal = Order>
    AVLTree Where(Predicate&& predicate, Traversal traversal = Order::LKP) const {
        AVLTree result;
        Traverse(traversal, [&](const Key& key, const Value& value) {
            if constexpr (std::is_invocable_v<Predicate&, const Key&, const Value&>) {
                if (std::invoke(predicate, key, value)) result.Insert(key, value);
            } else if (std::invoke(predicate, value)) result.Insert(key, value);
        });
        return result;
    }

    template <typename Accumulator, typename Function, typename Traversal = Order>
    Accumulator Reduce(Accumulator initial, Function&& combine, Traversal order = Order::LKP) const {
        Traverse(order, [&](const Key& key, const Value& value) {
            if constexpr (std::is_invocable_v<Function&, Accumulator, const Key&, const Value&>)
                initial = std::invoke(combine, std::move(initial), key, value);
            else
                initial = std::invoke(combine, std::move(initial), value);
        });
        return initial;
    }
};

#endif
