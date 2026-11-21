#include "TestCommon.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <sstream>

void SerializationFormats() {
    const std::string formats[] = {
        "{К}(Л)[П]", "{К}[П](Л)", "(Л){К}[П]",
        "(Л)[П]{К}", "[П]{К}(Л)", "[П](Л){К}",
        "{Л]К[П}", "<П>|Л|{К}", "ЛКП", "#К:@Л##П",
        "начало{К}(Л)[П]конец", "{K}(L)[P]"
    };
    const std::vector<std::vector<int>> sequences = {
        {}, {5}, {2, 1}, {2, 3}, {4, 2, 6, 1, 3, 5, 7},
        {3, 2, 5, 1, 4, 6}, {8, 3, 12, 2, 5, 10, 14, 1, 4, 6, 9, 11, 13, 15}
    };
    for (const auto& sequence : sequences) {
        TestReport::Input("Исходная последовательность", sequence);
        AVLTree<int, int> tree;
        for (int value : sequence) {
            CHECK(tree.Insert(value));
        }
        const auto before = Values(tree, Order::KLP);
        for (const auto& format : formats) {
            TestReport::Input("Исходная последовательность", sequence, "формат", format);
            auto restored = RoundTrip(tree, format);
            CHECK_EQUAL((Values(restored, Order::KLP)), (before));
        }
        CHECK_EQUAL((Values(tree, Order::KLP)), (before));
    }
    CHECK_EQUAL((AVLTree<int, int>().ToString()), ("#"));
    CHECK((AVLTree<int, int>::FromString("#").Empty()));
    AVLTree<int, int> single;
    CHECK(single.Insert(5));
    CHECK_EQUAL((single.ToString()), ("@{1:5=1:5}(#)[#]"));
    auto restored = AVLTree<int, int>::FromString(single.ToString());
    CHECK(restored.Remove(5));
    CHECK(single.Contains(5));
}

void SerializationTypes() {
    AVLTree<int, int> integers;
    for (int value : {0, -10, 10, std::numeric_limits<int>::min(), std::numeric_limits<int>::max()}) {
        CHECK(integers.Insert(value));
    }
    RoundTrip(integers);
    AVLTree<double, double> reals;
    for (double value : {0.0, -1.25, 0.1, 1e100, -1e-100,
                         std::numeric_limits<double>::min(), std::numeric_limits<double>::max(),
                         std::numeric_limits<double>::denorm_min()}) {
        CHECK(reals.Insert(value));
    }
    auto doubles = RoundTrip(reals, "[П](Л){К}");
    reals.Traverse(AVLTree<double, double>::Order::LKP, [&](double value) {
        CHECK(doubles.Contains(value));
    });
    AVLTree<double, double> negativeZero;
    CHECK(negativeZero.Insert(-0.0));
    auto zero = RoundTrip(negativeZero);
    zero.Traverse(AVLTree<double, double>::Order::LKP, [](double value) { CHECK(std::signbit(value)); });
    AVLTree<double, double> infinite;
    CHECK(infinite.Insert(std::numeric_limits<double>::infinity()));
    CHECK(infinite.Insert(-std::numeric_limits<double>::infinity()));
    RoundTrip(infinite);
    AVLTree<double, double> nan;
    ExpectInvalid([&] { nan.Insert(std::numeric_limits<double>::quiet_NaN()); });
    CHECK(nan.Empty());
    ExpectInvalid([&] { AVLTree<double, double>::FromString("@{3:nan=3:nan}(#)[#]"); });

    AVLTree<std::string, std::string> strings;
    const std::vector<std::string> values = {
        "", "two words", "{К}(Л)[П] #@:0123", "quotes: \" \\ \n\t",
        "русский текст", std::string("a\0b", 3)
    };
    for (const auto& value : values) {
        CHECK(strings.Insert(value));
    }
    auto restored = RoundTrip(strings, "|Л|{К}<П>");
    for (const auto& value : values) {
        CHECK(restored.Contains(value));
    }

    AVLTree<Record, Record> records;
    for (int key : {4, 2, 6, 1, 3, 5, 7}) {
        CHECK(records.Insert({key, "value with { } # @ : \" quotes"}));
    }
    RoundTrip(records, "(Л)[П]{К}");
    CHECK_EQUAL((RoundTrip(records).Size()), (records.Size()));
}

std::string EncodedIntNode(int value, const std::string& left = "#", const std::string& right = "#") {
    const std::string payload = std::to_string(value);
    const auto field = std::to_string(payload.size()) + ':' + payload;
    return "@{" + field + '=' + field + "}(" + left + ")[" + right + ']';
}

void SerializationErrors() {
    const auto tree = MakeTraversalTree();
    const std::string text = tree.ToString();
    for (const std::string format : {"", "К", "КЛ", "КЛЛ", "ККЛП", "КЛПП", "КЛX"}) {
        ExpectInvalid([&] { tree.ToString(format); });
        ExpectInvalid([&] { AVLTree<int, int>::FromString(text, format); });
        ExpectInvalid([&] { AVLTree<int, int>::FromString("#", format); });
    }
    for (std::size_t length = 0; length < text.size(); ++length) {
        TestReport::Input("Обрезанная строка", text.substr(0, length));
        ExpectInvalid([&] { AVLTree<int, int>::FromString(text.substr(0, length)); });
    }
    for (const std::string& bad : {
        text + "trailing", std::string("##"), std::string("@{1:5=1:5}(#)[#}"),
        std::string("@{-1:5=-1:5}(#)[#]"), std::string("@{999999999999999999999999999999:5=999999999999999999999999999999:5}(#)[#]"),
        std::string("@{3:abc=3:abc}(#)[#]"), std::string("@{2:5x=2:5x}(#)[#]"),
        std::string("@{0:=0:}(#)[#]"), std::string("@{10:5=10:5}(#)[#]"),
        EncodedIntNode(2, EncodedIntNode(2)),
        EncodedIntNode(2, EncodedIntNode(3)),
        EncodedIntNode(10, EncodedIntNode(5, "#", EncodedIntNode(12)), EncodedIntNode(15)),
        EncodedIntNode(3, EncodedIntNode(2, EncodedIntNode(1)))}) {
        TestReport::Input("Некорректная строка", bad);
        ExpectInvalid([&] { AVLTree<int, int>::FromString(bad); });
    }
    ExpectInvalid([&] { AVLTree<int, int>::FromString(text, "[П](Л){К}"); });
    std::string deep = "#";
    for (int key = 0; key < 300; ++key) {
        deep = EncodedIntNode(key, deep);
    }
    ExpectInvalid([&] { AVLTree<int, int>::FromString(deep); });
    auto target = MakeTraversalTree();
    ExpectInvalid([&] { target = AVLTree<int, int>::FromString(text + "!"); });
    CHECK_EQUAL((target.ToString()), (text));
    AVLTreeTestAccess::Check(target);
}

struct StreamValue {
    static inline int alive = 0;
    static inline int readsBeforeThrow = -1;
    static inline bool throwOnWrite = false;
    int key = 0;

    StreamValue() { ++alive; }
    explicit StreamValue(int key) : key(key) { ++alive; }
    StreamValue(const StreamValue& value) : key(value.key) { ++alive; }
    StreamValue(StreamValue&& value) noexcept : key(value.key) { ++alive; }
    ~StreamValue() { --alive; }
};

std::ostream& operator<<(std::ostream& stream, const StreamValue& value) {
    if (StreamValue::throwOnWrite) {
        throw std::runtime_error("Ошибка записи");
    }
    return stream << value.key;
}

std::istream& operator>>(std::istream& stream, StreamValue& value) {
    if (StreamValue::readsBeforeThrow == 0) {
        throw std::runtime_error("Ошибка чтения");
    }
    if (StreamValue::readsBeforeThrow > 0) {
        --StreamValue::readsBeforeThrow;
    }
    return stream >> value.key;
}

struct StreamOrderFailures {
    static inline bool fail = false;
    bool operator()(const StreamValue& a, const StreamValue& b) const {
        if (fail) {
            throw std::runtime_error("Ошибка сравнения");
        }
        return a.key < b.key;
    }
};

inline bool operator<(const StreamValue& a, const StreamValue& b) {
    return StreamOrderFailures{}(a, b);
}

void ResetSerializationFailures() {
    StreamValue::readsBeforeThrow = -1;
    StreamValue::throwOnWrite = false;
    StreamOrderFailures::fail = false;
}

void SerializationExceptions() {
    using Tree = AVLTree<StreamValue, StreamValue>;
    CHECK_EQUAL((StreamValue::alive), (0));
    const auto source = MakeTraversalTree();
    for (const std::string format : {"{К}(Л)[П]", "(Л)[П]{К}"}) {
        const std::string text = source.ToString(format);
        for (int budget = 0; budget < 7; ++budget) {
            StreamValue::readsBeforeThrow = budget;
            ExpectException([&] { Tree::FromString(text, format); });
            CHECK_EQUAL((StreamValue::alive), (0));
        }
        StreamValue::readsBeforeThrow = -1;
        ExpectInvalid([&] { Tree::FromString(text.substr(0, text.size() - 1), format); });
        CHECK_EQUAL((StreamValue::alive), (0));
        StreamOrderFailures::fail = true;
        ExpectException([&] { Tree::FromString(text, format); });
        StreamOrderFailures::fail = false;
        CHECK_EQUAL((StreamValue::alive), (0));
        {
            auto restored = Tree::FromString(text, format);
            CHECK_EQUAL((StreamValue::alive), (14));
            AVLTreeTestAccess::Check(restored);
            StreamValue::throwOnWrite = true;
            ExpectException([&] { restored.ToString(format); });
            StreamValue::throwOnWrite = false;
            CHECK_EQUAL((restored.ToString(format)), (text));
        }
        CHECK_EQUAL((StreamValue::alive), (0));
    }
    for (const std::string& bad : {
        EncodedIntNode(2, EncodedIntNode(2)),
        EncodedIntNode(3, EncodedIntNode(2, EncodedIntNode(1)))}) {
        ExpectInvalid([&] { Tree::FromString(bad, "{К}(Л)[П]"); });
        CHECK_EQUAL((StreamValue::alive), (0));
    }
}

void RestoredTreeOperations() {
    auto tree = AVLTree<int, int>::FromString(MakeTraversalTree().ToString());
    CHECK(tree.Contains(4));
    CHECK_EQUAL((tree.Insert(4)), (false));
    CHECK(tree.Insert(8));
    CHECK(tree.Remove(2));
    CHECK_EQUAL((tree.Reduce(0, [](int sum, int value) { return sum + value; })), (34));
    auto even = tree.Where([](int value) { return value % 2 == 0; });
    auto mapped = tree.Map([](int value) { return -value; });
    auto subtree = tree.ExtractSubtree(6);
    CHECK(tree.ContainsSubtree(subtree));
    CHECK_EQUAL((Values(even)), (std::vector<int>({4, 6, 8})));
    CHECK_EQUAL((Values(mapped)), (std::vector<int>({-1, -3, -4, -5, -6, -7, -8})));
    for (const auto* result : {&tree, &even, &mapped, &subtree}) {
        AVLTreeTestAccess::Check(*result);
        RoundTrip(*result);
    }
}

std::string ParentPairText(const std::string& value, const std::string& parent, bool root = false) {
    auto frame = [](const std::string& text) {
        return std::to_string(text.size()) + ':' + text;
    };
    return '(' + frame(value) + '=' + frame(value) + ',' + (root ? "#" : frame(parent)) + ')';
}

void ParentPairsOrderAndShape() {
    for (const std::string text : {"", " \n\t"}) {
        auto empty = AVLTree<int, int>::FromParentPairs(text);
        CHECK(empty.Empty());
        AVLTreeTestAccess::Check(empty);
    }
    auto leaf = AVLTree<int, int>::FromParentPairs("(1:5=1:5,#)");
    CHECK_EQUAL((leaf.ToString()), ("@{1:5=1:5}(#)[#]"));
    AVLTreeTestAccess::Check(leaf);
    for (int child : {1, 3}) {
        auto tree = AVLTree<int, int>::FromParentPairs(
            ParentPairText(std::to_string(child), "2") + "(1:2=1:2,#)");
        CHECK_EQUAL((tree.Size()), (2));
        CHECK(tree.Contains(child));
        CHECK_EQUAL((AVLTreeTestAccess::Root(tree)), (2));
        AVLTreeTestAccess::Check(tree);
    }
    const std::array<std::string, 6> records = {
        "(1:3=1:3,#)", "(1:2=1:2,1:3)", "(1:5=1:5,1:3)",
        "(1:1=1:1,1:2)", "(1:4=1:4,1:5)", "(1:6=1:6,1:5)"
    };
    AVLTree<int, int> expected;
    for (int value : {3, 2, 5, 1, 4, 6}) {
        CHECK(expected.Insert(value));
    }
    std::array<int, 6> order{0, 1, 2, 3, 4, 5};
    do {
        std::string text;
        for (int index : order) {
            text += records[index] + " \n";
        }
        TestReport::Input("Пары узел–родитель", text);
        auto restored = AVLTree<int, int>::FromParentPairs(text);
        CHECK_EQUAL((restored.ToString()), (expected.ToString()));
        CHECK_EQUAL((Values(restored, Order::KLP)), (std::vector<int>({3, 2, 1, 5, 4, 6})));
        AVLTreeTestAccess::Check(restored);
    } while (std::next_permutation(order.begin(), order.end()));
}

void ParentPairsTypesAndComparator() {
    const std::string root = "middle (,):#\n";
    const std::string right("z\0value", 7);
    std::string text = ParentPairText("", root) + ParentPairText(right, root)
                     + ParentPairText(root, "", true);
    auto strings = AVLTree<std::string, std::string>::FromParentPairs(text);
    text.clear();
    CHECK_EQUAL((strings.Size()), (3));
    CHECK(strings.Contains(""));
    CHECK(strings.Contains(root));
    CHECK(strings.Contains(right));
    AVLTreeTestAccess::Check(strings);
    RoundTrip(strings);
    auto hash = AVLTree<std::string, std::string>::FromParentPairs(ParentPairText("#", "", true));
    CHECK(hash.Contains("#"));
    AVLTreeTestAccess::Check(hash);

    auto reals = AVLTree<double, double>::FromParentPairs("(4:0.25=4:0.25,3:0.5)(3:1.5=3:1.5,3:0.5)(3:0.5=3:0.5,#)");
    CHECK_EQUAL((reals.Size()), (3));
    CHECK(reals.Contains(0.25));
    CHECK(reals.Contains(0.5));
    CHECK(reals.Contains(1.5));
    AVLTreeTestAccess::Check(reals);

    auto payload = [](int key, const std::string& label) {
        std::ostringstream out;
        out << Record{key, label};
        return out.str();
    };
    const std::string records = ParentPairText(payload(2, "child two"), payload(4, "parent alias"))
                              + ParentPairText(payload(6, "child six"), payload(4, "another alias"))
                              + ParentPairText(payload(4, "root"), "", true);
    auto tree = AVLTree<Record, Record>::FromParentPairs(records);
    CHECK_EQUAL((tree.Reduce(std::string(), [](std::string result, const Record& value) {
        return result + std::to_string(value.key);
    })), ("642"));
    CHECK_EQUAL((AVLTreeTestAccess::Root(tree).text), ("root"));
    AVLTreeTestAccess::Check(tree);
    RoundTrip(tree, "{К}(Л)[П]");
    ExpectInvalid([&] {
        AVLTree<Record, Record>::FromParentPairs(
            records + ParentPairText(payload(2, "duplicate with other text"), payload(4, "")));
    });
}

void ParentPairsErrors() {
    const std::string invalid[] = {
        "#", "()", "(1:2)", "(1:2=1:2,)", "(1:2=1:2,#", "(1:2=1:2,#)junk", "(1:2=1:2;#)",
        "(2:2=2:2,#)", "(1:x,#)", "(1:2=1:2,1:x)", "(1:2=1:2,#) (1:1=1:1,1:2", "(-1:2,#)",
        "(999999999999999999999999999999999:2=999999999999999999999999999999999:2,#)",
        "(1:1=1:1,1:2)",                            // no root
        "(1:1=1:1,#)(1:2=1:2,#)",                       // multiple roots
        "(1:2=1:2,#)(1:2=1:2,1:2)",                     // duplicate value
        "(1:2=1:2,#)(1:1=1:1,1:2)(1:1=1:1,1:2)",            // repeated pair
        "(1:2=1:2,#)(1:1=1:1,1:9)",                     // missing parent
        "(1:2=1:2,#)(1:1=1:1,1:1)",                     // self-reference
        "(1:1=1:1,1:2)(1:2=1:2,1:1)",                   // cycle without root
        "(2:10=2:10,#)(1:1=1:1,1:2)(1:2=1:2,1:1)",           // disconnected cycle
        "(2:10=2:10,#)(1:1=1:1,1:2)(1:2=1:2,1:3)(1:3=1:3,1:1)", // longer cycle
        "(1:4=1:4,#)(1:1=1:1,1:4)(1:2=1:2,1:4)",            // two left children
        "(1:4=1:4,#)(1:5=1:5,1:4)(1:6=1:6,1:4)",            // two right children
        "(1:4=1:4,#)(1:2=1:2,1:4)(1:6=1:6,1:4)(1:5=1:5,1:2)",   // global BST violation
        "(1:3=1:3,#)(1:2=1:2,1:3)(1:1=1:1,1:2)"              // AVL violation
    };
    for (const auto& text : invalid) {
        TestReport::Input("Некорректные пары узел–родитель", text);
        ExpectInvalid([&] { AVLTree<int, int>::FromParentPairs(text); });
    }
    auto target = MakeTraversalTree();
    const auto before = target.ToString();
    ExpectInvalid([&] { target = AVLTree<int, int>::FromParentPairs(invalid[0]); });
    CHECK_EQUAL((target.ToString()), (before));
    AVLTreeTestAccess::Check(target);
}

void ParentPairsExceptions() {
    using Tree = AVLTree<StreamValue, StreamValue>;
    const std::string text = "(1:1=1:1,1:2)(1:3=1:3,1:2)(1:2=1:2,#)";
    CHECK_EQUAL((StreamValue::alive), (0));
    for (int budget = 0; budget < 5; ++budget) {
        StreamValue::readsBeforeThrow = budget;
        ExpectException([&] { Tree::FromParentPairs(text); });
        CHECK_EQUAL((StreamValue::alive), (0));
    }
    StreamValue::readsBeforeThrow = -1;
    StreamOrderFailures::fail = true;
    ExpectException([&] { Tree::FromParentPairs(text); });
    StreamOrderFailures::fail = false;
    CHECK_EQUAL((StreamValue::alive), (0));
    for (const std::string& bad : {
        text + "(1:4=1:4,", std::string("(1:1=1:1,#)(1:1=1:1,#)"),
        std::string("(1:2=1:2,#)(1:1=1:1,1:9)"), std::string("(2:10=2:10,#)(1:1=1:1,1:2)(1:2=1:2,1:1)"),
        std::string("(1:4=1:4,#)(1:2=1:2,1:4)(1:6=1:6,1:4)(1:5=1:5,1:2)"),
        std::string("(1:3=1:3,#)(1:2=1:2,1:3)(1:1=1:1,1:2)")}) {
        ExpectInvalid([&] { Tree::FromParentPairs(bad); });
        CHECK_EQUAL((StreamValue::alive), (0));
    }
    {
        auto tree = Tree::FromParentPairs(text);
        CHECK_EQUAL((tree.Size()), (3));
        CHECK_EQUAL((StreamValue::alive), (6));
        AVLTreeTestAccess::Check(tree);
    }
    CHECK_EQUAL((StreamValue::alive), (0));
}

void ParentPairsExistingOperations() {
    const std::string text = "(1:1=1:1,1:2)(1:3=1:3,1:2)(1:5=1:5,1:6)(1:7=1:7,1:6)"
                             "(1:2=1:2,1:4)(1:6=1:6,1:4)(1:4=1:4,#)";
    auto tree = AVLTree<int, int>::FromParentPairs(text);
    auto independent = AVLTree<int, int>::FromParentPairs(text);
    CHECK_EQUAL((tree.ToString()), (MakeTraversalTree().ToString()));
    CHECK_EQUAL((tree.Insert(4)), (false));
    CHECK(tree.Insert(8));
    CHECK(tree.Remove(2));
    CHECK(independent.Contains(2));
    CHECK_EQUAL((independent.Contains(8)), (false));
    CHECK(independent.Remove(3));
    CHECK(tree.Contains(3));
    CHECK_EQUAL((tree.Reduce(0, [](int sum, int value) { return sum + value; })), (34));
    auto mapped = tree.Map([](int value) { return -value; });
    auto even = tree.Where([](int value) { return value % 2 == 0; });
    auto subtree = tree.ExtractSubtree(6);
    CHECK(tree.ContainsSubtree(subtree));
    CHECK_EQUAL((Values(mapped)), (std::vector<int>({-1, -3, -4, -5, -6, -7, -8})));
    CHECK_EQUAL((Values(even)), (std::vector<int>({4, 6, 8})));
    for (const auto* result : {&tree, &independent, &mapped, &even, &subtree}) {
        AVLTreeTestAccess::Check(*result);
        RoundTrip(*result);
    }
}
