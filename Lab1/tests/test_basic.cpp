#include "TestCommon.h"

#include <algorithm>
#include <array>
#include <random>
#include <set>

void BasicOperations() {
    AVLTree<int, int> tree;
    CHECK(tree.Empty());
    CHECK_EQUAL((tree.Size()), (0));
    CHECK_EQUAL((tree.Contains(10)), (false));
    CHECK_EQUAL((tree.Remove(10)), (false));
    AVLTreeTestAccess::Check(tree);

    CHECK(tree.Insert(10));
    CHECK_EQUAL((tree.Size()), (1));
    CHECK(tree.Contains(10));
    CHECK_EQUAL((tree.Contains(11)), (false));
    CHECK_EQUAL((tree.Insert(10)), (false));
    CHECK_EQUAL((tree.Size()), (1));
    AVLTreeTestAccess::Check(tree);
    CHECK(tree.Remove(10));
    CHECK(tree.Empty());
    CHECK_EQUAL((tree.Remove(10)), (false));
    AVLTreeTestAccess::Check(tree);

    // Leaf, one child, two children, and the current root.
    for (int value : {20, 10, 40, 5, 15, 30, 50, 35}) {
        CHECK(tree.Insert(value));
        AVLTreeTestAccess::Check(tree);
    }
    for (int value : {5, 30, 20}) {
        CHECK(tree.Remove(value));
        CHECK_EQUAL((tree.Contains(value)), (false));
        AVLTreeTestAccess::Check(tree);
    }
    CHECK_EQUAL((tree.Remove(99)), (false));
    AVLTreeTestAccess::Check(tree);
    while (!tree.Empty()) {
        const int root = AVLTreeTestAccess::Root(tree);
        CHECK(tree.Remove(root));
        CHECK_EQUAL((tree.Contains(root)), (false));
        AVLTreeTestAccess::Check(tree);
    }

    // A root with exactly one child, on either side.
    for (int child : {5, 15}) {
        CHECK(tree.Insert(10));
        CHECK(tree.Insert(child));
        AVLTreeTestAccess::Check(tree);
        CHECK(tree.Remove(10));
        CHECK_EQUAL((AVLTreeTestAccess::Root(tree)), (child));
        AVLTreeTestAccess::Check(tree);
        CHECK(tree.Remove(child));
        AVLTreeTestAccess::Check(tree);
    }
}

void Rotations() {
    const int sequences[][3] = {
        {30, 20, 10}, // LL
        {10, 20, 30}, // RR
        {30, 10, 20}, // LR
        {10, 30, 20}  // RL
    };
    for (const auto& sequence : sequences) {
        TestReport::Input("Последовательность вставок для поворота", sequence);
        AVLTree<int, int> tree;
        for (int value : sequence) {
            CHECK(tree.Insert(value));
            AVLTreeTestAccess::Check(tree);
        }
        CHECK_EQUAL((AVLTreeTestAccess::Root(tree)), (20));
        CHECK_EQUAL((tree.Size()), (3));
        for (int value : sequence) {
            CHECK(tree.Contains(value));
        }
    }

    struct Case {
        std::initializer_list<int> values;
        int removed;
        int root;
    };
    const Case cases[] = {
        {{4, 2, 5, 1, 3}, 5, 2}, // LL, child balance is zero
        {{2, 1, 4, 3, 5}, 1, 4}, // RR, child balance is zero
        {{5, 2, 6, 4}, 6, 4},    // LR
        {{2, 1, 5, 3}, 1, 3}     // RL
    };
    for (const auto& test : cases) {
        TestReport::Input("Вставки", test.values, "удаление", test.removed, "ожидаемый корень", test.root);
        AVLTree<int, int> tree;
        for (int value : test.values) {
            CHECK(tree.Insert(value));
            AVLTreeTestAccess::Check(tree);
        }
        CHECK(tree.Remove(test.removed));
        CHECK_EQUAL((AVLTreeTestAccess::Root(tree)), (test.root));
        CHECK_EQUAL((tree.Contains(test.removed)), (false));
        AVLTreeTestAccess::Check(tree);
    }
}

void Sequences() {
    AVLTree<int, int> tree;
    std::set<int> reference;
    std::mt19937 random(2026);
    std::uniform_int_distribution<int> value(-100, 100);
    std::uniform_int_distribution<int> operation(0, 2);
    for (int step = 0; step < 5000; ++step) {
        const int key = value(random);
        const int selectedOperation = operation(random);
        TestReport::Input("Генератор", 2026, "шаг", step, "операция 0=вставка, 1=удаление, 2=поиск", selectedOperation, "ключ", key);
        switch (selectedOperation) {
        case 0:
            CHECK_EQUAL((tree.Insert(key)), (reference.insert(key).second));
            break;
        case 1:
            CHECK_EQUAL((tree.Remove(key)), ((reference.erase(key) != 0)));
            break;
        default:
            CHECK_EQUAL((tree.Contains(key)), ((reference.count(key) != 0)));
        }
        CHECK_EQUAL((tree.Size()), (reference.size()));
        AVLTreeTestAccess::Check(tree);
        for (int keyToFind = -100; keyToFind <= 100; ++keyToFind) {
            TestReport::Input("Генератор", 2026, "шаг", step, "поиск ключа", keyToFind);
            CHECK_EQUAL((tree.Contains(keyToFind)), ((reference.count(keyToFind) != 0)));
        }
    }
    for (int key : reference) {
        CHECK(tree.Remove(key));
        AVLTreeTestAccess::Check(tree);
    }
    CHECK(tree.Empty());

    for (int key = 0; key < 1000; ++key) {
        TestReport::Input("Последовательная вставка", key);
        CHECK(tree.Insert(key));
        AVLTreeTestAccess::Check(tree);
    }
    for (int key = 999; key >= 0; --key) {
        TestReport::Input("Последовательное удаление", key);
        CHECK(tree.Remove(key));
        AVLTreeTestAccess::Check(tree);
    }
    CHECK(tree.Empty());

    std::array<int, 6> order{0, 1, 2, 3, 4, 5};
    do {
        for (int key : order) {
            TestReport::Input("Перестановка", order, "вставка", key);
            CHECK(tree.Insert(key));
            AVLTreeTestAccess::Check(tree);
        }
        for (int key = 0; key < 6; ++key) {
            TestReport::Input("Перестановка вставок", order, "удаление", key);
            CHECK(tree.Remove(key));
            AVLTreeTestAccess::Check(tree);
        }
    } while (std::next_permutation(order.begin(), order.end()));
}

void TypesAndComparator() {
    AVLTree<std::string, std::string> strings;
    const std::string apple = "apple";
    CHECK(strings.Insert(apple));
    CHECK(strings.Insert("pear"));
    CHECK(strings.Insert("banana"));
    CHECK_EQUAL((strings.Insert("apple")), (false));
    CHECK(strings.Contains("pear"));
    CHECK_EQUAL((strings.Contains("plum")), (false));
    AVLTreeTestAccess::Check(strings);
    CHECK(strings.Remove("banana"));
    CHECK_EQUAL((strings.Remove("banana")), (false));
    AVLTreeTestAccess::Check(strings);

    AVLTree<Record, Record> records;
    for (int key : {2, 1, 3, 4}) {
        CHECK(records.Insert({key, "stored"}));
        AVLTreeTestAccess::Check(records);
    }
    CHECK_EQUAL((records.Insert({2, "different text"})), (false));
    CHECK(records.Contains({2, "search"}));
    CHECK(records.Remove({2, "remove"}));
    CHECK_EQUAL((records.Contains({2, "search"})), (false));
    AVLTreeTestAccess::Check(records);

    auto moved = std::move(records);
    CHECK(records.Empty());
    CHECK(moved.Contains({4, ""}));
    AVLTreeTestAccess::Check(records);
    AVLTreeTestAccess::Check(moved);
    AVLTree<Record, Record> target;
    CHECK(target.Insert({9, "old"}));
    target = std::move(moved);
    CHECK(moved.Empty());
    CHECK_EQUAL((target.Contains({9, ""})), (false));
    CHECK(target.Contains({4, ""}));
    AVLTreeTestAccess::Check(moved);
    AVLTreeTestAccess::Check(target);
}

void LifetimeAndMove() {
    CHECK_EQUAL((Tracked::alive), (0));
    {
        AVLTree<Tracked, Tracked> source;
        for (int key : {4, 2, 6, 1, 3, 5, 7}) {
            CHECK(source.Insert(Tracked(key)));
            CHECK_EQUAL((Tracked::alive), (2 * static_cast<int>(source.Size())));
            AVLTreeTestAccess::Check(source);
        }
        const Tracked value(8);
        Tracked::throwOnCopy = true;
        ExpectException([&] { source.Insert(value); });
        CHECK_EQUAL((source.Size()), (7));
        CHECK_EQUAL((Tracked::alive), (15));
        CHECK_EQUAL((source.Contains(value)), (false));
        AVLTreeTestAccess::Check(source);
        CHECK(source.Remove(Tracked(4)));
        CHECK_EQUAL((Tracked::alive), (13));
        AVLTreeTestAccess::Check(source);
        Tracked::throwOnCopy = false;

        auto moved = std::move(source);
        CHECK(source.Empty());
        CHECK_EQUAL((moved.Size()), (6));
        CHECK(source.Insert(Tracked(9)));
        AVLTreeTestAccess::Check(source);
        AVLTreeTestAccess::Check(moved);
        AVLTree<Tracked, Tracked> target;
        CHECK(target.Insert(Tracked(99)));
        target = std::move(moved);
        CHECK(moved.Empty());
        CHECK_EQUAL((target.Size()), (6));
        CHECK_EQUAL((Tracked::alive), (15));
        auto& same = target;
        target = std::move(same);
        CHECK_EQUAL((target.Size()), (6));
        AVLTreeTestAccess::Check(target);
        AVLTreeTestAccess::Check(moved);
    }
    CHECK_EQUAL((Tracked::alive), (0));

    AVLTree<int, int> empty;
    auto other = std::move(empty);
    CHECK(other.Insert(1));
    other = std::move(empty);
    CHECK(other.Empty());
    AVLTreeTestAccess::Check(empty);
    AVLTreeTestAccess::Check(other);
}

void ComparisonExceptions() {
    int remaining = 1000;
    AVLTree<ThrowingKey, int> tree;
    ThrowingKey::remaining = &remaining;
    for (int key : {4, 2, 6, 1, 3, 5, 7}) {
        CHECK(tree.Insert(key, key));
    }
    for (int budget : {0, 1, 2}) {
        remaining = budget;
        ExpectException([&] { tree.Insert(8, 8); });
        remaining = budget;
        ExpectException([&] { tree.Remove(7); });
        remaining = budget;
        ExpectException([&] { tree.Contains(7); });
        remaining = 1000;
        CHECK_EQUAL((tree.Size()), (7));
        CHECK_EQUAL((tree.Contains(8)), (false));
        for (int key = 1; key <= 7; ++key) {
            CHECK(tree.Contains(key));
        }
        AVLTreeTestAccess::Check(tree);
    }
}
