#include "TestCommon.h"


void Traversals() {
    const auto tree = MakeTraversalTree();
    const AVLTree<int, int> empty;
    const struct {
        Order order;
        std::vector<int> expected;
    } cases[] = {
        {Order::KLP, {4, 2, 1, 3, 6, 5, 7}},
        {Order::KPL, {4, 6, 7, 5, 2, 3, 1}},
        {Order::LKP, {1, 2, 3, 4, 5, 6, 7}},
        {Order::LPK, {1, 3, 2, 5, 7, 6, 4}},
        {Order::PKL, {7, 6, 5, 4, 3, 2, 1}},
        {Order::PLK, {7, 5, 6, 3, 1, 2, 4}}
    };
    for (const auto& test : cases) {
        TestReport::Input("Дерево 4,2,6,1,3,5,7; порядок обхода", test.order);
        CHECK_EQUAL((Values(tree, test.order)), (test.expected));
        empty.Traverse(test.order, [](int) { CHECK(false); });
    }
    for (const auto* source : {&tree, &empty}) {
        bool thrown = false;
        try {
            source->Traverse(static_cast<Order>(99), [](int) { CHECK(false); });
        } catch (const InvalidArgumentException&) {
            thrown = true;
        }
        CHECK(thrown);
    }
    AVLTreeTestAccess::Check(tree);
}

void MapOperation() {
    auto tree = MakeTraversalTree();
    const auto before = Values(tree, Order::KLP);
    auto increased = tree.Map([](int value) { return value + 10; });
    auto reversed = tree.Map([](int value) { return -value; });
    auto duplicates = tree.Map([](int value) { return value % 2; });
    CHECK_EQUAL((Values(increased)), (std::vector<int>({11, 12, 13, 14, 15, 16, 17})));
    CHECK_EQUAL((Values(reversed)), (std::vector<int>({-1, -2, -3, -4, -5, -6, -7})));
    CHECK_EQUAL((Values(duplicates)), (std::vector<int>({1, 0, 1, 0, 1, 0, 1})));
    CHECK_EQUAL((Values(tree, Order::KLP)), (before));
    AVLTreeTestAccess::Check(tree);
    AVLTreeTestAccess::Check(increased);
    AVLTreeTestAccess::Check(reversed);
    AVLTreeTestAccess::Check(duplicates);

    auto identity = tree.Map([](int value) { return value; });
    CHECK(identity.Remove(4));
    CHECK(tree.Contains(4));
    CHECK(tree.Remove(1));
    CHECK(identity.Contains(1));
    AVLTreeTestAccess::Check(tree);
    AVLTreeTestAccess::Check(identity);

    const AVLTree<int, int> empty;
    auto result = empty.Map([](int) -> int { CHECK(false); return 0; });
    CHECK(result.Empty());
    AVLTreeTestAccess::Check(result);
}

void WhereOperation() {
    auto tree = MakeTraversalTree();
    const auto before = Values(tree, Order::KLP);
    auto none = tree.Where([](int) { return false; });
    auto even = tree.Where([](int value) { return value % 2 == 0; });
    auto all = tree.Where([](int) { return true; });
    CHECK(none.Empty());
    CHECK_EQUAL((Values(even)), (std::vector<int>({2, 4, 6})));
    CHECK_EQUAL((Values(all)), (std::vector<int>({1, 2, 3, 4, 5, 6, 7})));
    CHECK_EQUAL((Values(tree, Order::KLP)), (before));
    AVLTreeTestAccess::Check(tree);
    AVLTreeTestAccess::Check(none);
    AVLTreeTestAccess::Check(even);
    AVLTreeTestAccess::Check(all);
    CHECK(all.Remove(4));
    CHECK(tree.Contains(4));
    CHECK(tree.Remove(1));
    CHECK(all.Contains(1));
    AVLTreeTestAccess::Check(tree);
    AVLTreeTestAccess::Check(all);

    const AVLTree<int, int> empty;
    auto result = empty.Where([](int) -> bool { CHECK(false); return false; });
    CHECK(result.Empty());
    AVLTreeTestAccess::Check(result);
}

void ReduceOperation() {
    const auto tree = MakeTraversalTree();
    CHECK_EQUAL((tree.Reduce(10, [](int sum, int value) { return sum + value; })), (38));
    auto concatenate = [](std::string text, int value) {
        return text + std::to_string(value);
    };
    CHECK_EQUAL((tree.Reduce(std::string("values:"), concatenate)), ("values:1234567"));
    CHECK_EQUAL((tree.Reduce(std::string(), concatenate, Order::KPL)), ("4675231"));
    CHECK_EQUAL((tree.Reduce(0, [](int acc, int value) { return acc * 10 + value; },
                      Order::LPK)), (1325764));
    const AVLTree<int, int> empty;
    CHECK_EQUAL((empty.Reduce(42, [](int, int) -> int { CHECK(false); return 0; })), (42));
    CHECK_EQUAL((empty.Reduce(std::string("initial"), concatenate)), ("initial"));
    CHECK_EQUAL((Values(tree)), (std::vector<int>({1, 2, 3, 4, 5, 6, 7})));
    AVLTreeTestAccess::Check(tree);
}

void FunctionalComparator() {
    AVLTree<Record, Record> tree;
    for (int key : {2, 1, 3}) {
        CHECK(tree.Insert({key, "original"}));
    }
    auto mapped = tree.Map([](const Record& value) {
        return Record{-value.key, "mapped"};
    });
    auto filtered = tree.Where([](const Record& value) { return value.key != 2; });
    auto keys = [](std::string text, const Record& value) {
        return text + std::to_string(value.key) + ",";
    };
    CHECK_EQUAL((tree.Reduce(std::string(), keys)), ("3,2,1,"));
    CHECK_EQUAL((mapped.Reduce(std::string(), keys)), ("-3,-2,-1,"));
    CHECK_EQUAL((filtered.Reduce(std::string(), keys)), ("3,1,"));
    auto duplicates = tree.Map([](const Record& value) {
        return Record{0, value.text};
    });
    CHECK_EQUAL((duplicates.Size()), (3));
    CHECK(duplicates.Contains({2, "different text"}));
    CHECK_EQUAL((duplicates.Find({2, ""})->key), (0));
    AVLTreeTestAccess::Check(tree);
    AVLTreeTestAccess::Check(mapped);
    AVLTreeTestAccess::Check(filtered);
    AVLTreeTestAccess::Check(duplicates);
}

void FunctionalExceptions() {
    const auto tree = MakeTraversalTree();
    const auto before = Values(tree, Order::KLP);
    auto failAtFour = [](int value) {
        if (value == 4) {
            throw std::runtime_error("Ошибка пользовательской функции");
        }
        return value;
    };
    int visits = 0;
    ExpectException([&] {
        tree.Traverse(Order::LKP, [&](int value) {
            ++visits;
            failAtFour(value);
        });
    });
    CHECK_EQUAL((visits), (4));
    ExpectException([&] { tree.Map(failAtFour); });
    ExpectException([&] { tree.Where(failAtFour); });
    ExpectException([&] {
        tree.Reduce(0, [&](int sum, int value) { return sum + failAtFour(value); });
    });
    CHECK_EQUAL((Values(tree, Order::KLP)), (before));
    AVLTreeTestAccess::Check(tree);

    CHECK_EQUAL((Tracked::alive), (0));
    {
        AVLTree<Tracked, Tracked> tracked;
        for (int key : {4, 2, 6, 1, 3, 5, 7}) {
            CHECK(tracked.Insert(Tracked(key)));
        }
        ExpectException([&] {
            tracked.Map([&](const Tracked& value) {
                return Tracked(failAtFour(value.key));
            });
        });
        CHECK_EQUAL((Tracked::alive), (14));
        ExpectException([&] {
            tracked.Where([&](const Tracked& value) { return failAtFour(value.key); });
        });
        CHECK_EQUAL((Tracked::alive), (14));
        ExpectException([&] {
            tracked.Where([](const Tracked& value) {
                if (value.key == 4) {
                    Tracked::throwOnCopy = true;
                }
                return true;
            });
        });
        Tracked::throwOnCopy = false;
        CHECK_EQUAL((Tracked::alive), (14));
        CHECK_EQUAL((tracked.Size()), (7));
        AVLTreeTestAccess::Check(tracked);
    }
    CHECK_EQUAL((Tracked::alive), (0));
}
