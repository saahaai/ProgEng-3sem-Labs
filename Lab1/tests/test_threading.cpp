#include "TestCommon.h"

#include <functional>

void ThreadOrdersAndChanges() {
    using Tree = AVLTree<int, int>;
    using Order = Tree::Order;
    Tree tree;
    ExpectInvalid([&] { tree.TraverseThreaded([](int) {}); });
    CheckAllThreads(tree);
    tree.Thread();
    CHECK_EQUAL((tree.Remove(0)), (false));
    CHECK(tree.IsThreaded());
    for (int value : {30, 20, 10, 40, 50, 25, 27, 26, 5, 7, 45, 42}) {
        CHECK(tree.Insert(value));
        CHECK_EQUAL((tree.IsThreaded()), (false));
        AVLTreeTestAccess::CheckThread(tree, Order::LKP);
        ExpectInvalid([&] { tree.TraverseThreaded([](int) {}); });
        CheckAllThreads(tree);
        CHECK_EQUAL((tree.Insert(value)), (false));
        CHECK_EQUAL((tree.Remove(999)), (false));
        CHECK_EQUAL((tree.Contains(999)), (false));
        CHECK(tree.IsThreaded());
        AVLTreeTestAccess::CheckThread(tree, Order::PLK);
    }
    tree.Thread();
    std::vector<int> actual;
    tree.TraverseThreaded([&](int value) { actual.push_back(value); });
    CHECK_EQUAL((actual), (Values(tree)));
    for (int invalid : {-1, 6, 100}) {
        ExpectInvalid([&] { tree.Thread(static_cast<Order>(invalid)); });
        AVLTreeTestAccess::CheckThread(tree, Order::LKP);
    }
    ExpectException([&] { tree.TraverseThreaded([](int) { throw std::runtime_error("Ошибка функции обхода"); }); });
    AVLTreeTestAccess::CheckThread(tree, Order::LKP);
    while (!tree.Empty()) {
        CHECK(tree.Remove(AVLTreeTestAccess::Root(tree)));
        CHECK_EQUAL((tree.IsThreaded()), (false));
        AVLTreeTestAccess::CheckThread(tree, Order::LKP);
        CheckAllThreads(tree);
    }
    // Explicit LL, RR, LR and RL rotations with an active thread before each insertion.
    for (const auto& values : {std::vector<int>{3, 2, 1}, {1, 2, 3}, {3, 1, 2}, {1, 3, 2}}) {
        Tree rotated;
        for (int x : values) {
            rotated.Thread();
            CHECK(rotated.Insert(x));
            CHECK_EQUAL((rotated.IsThreaded()), (false));
            CheckAllThreads(rotated);
        }
        CHECK_EQUAL((AVLTreeTestAccess::Root(rotated)), (2));
    }
    struct DeleteCase { std::vector<int> values; int removed; int root; };
    for (const auto& test : {DeleteCase{{4, 2, 5, 1, 3}, 5, 2},
                            DeleteCase{{2, 1, 4, 3, 5}, 1, 4},
                            DeleteCase{{5, 2, 6, 4}, 6, 4},
                            DeleteCase{{2, 1, 5, 3}, 1, 3}}) {
        Tree rotated;
        for (int x : test.values) rotated.Insert(x);
        rotated.Thread();
        CHECK(rotated.Remove(test.removed));
        CHECK_EQUAL((rotated.IsThreaded()), (false));
        AVLTreeTestAccess::CheckThread(rotated, Order::LKP);
        CHECK_EQUAL((AVLTreeTestAccess::Root(rotated)), (test.root));
        CheckAllThreads(rotated);
    }
    AVLTree<int, int> reverse;
    for (int value : {4, 2, 6, 1, 3, 5, 7}) reverse.Insert(value);
    CheckAllThreads(reverse);
    CHECK(reverse.Remove(4));
    CheckAllThreads(reverse);
}

void ThreadMoveAndIndependentResults() {
    using Tree = AVLTree<int, int>;
    using Order = Tree::Order;
    Tree source = MakeTraversalTree();
    source.Thread(Order::KPL);
    auto mapped = source.Map([](int x) { return x * 2; });
    auto filtered = source.Where([](int x) { return x % 2; });
    auto subtree = source.ExtractSubtree(2);
    auto restored = Tree::FromString(source.ToString());
    CHECK(source.ContainsSubtree(subtree));
    CHECK_EQUAL((source.Reduce(0, [](int a, int b) { return a + b; })), (28));
    AVLTreeTestAccess::CheckThread(source, Order::KPL);
    for (auto* result : {&mapped, &filtered, &subtree, &restored}) {
        CHECK_EQUAL((result->IsThreaded()), (false));
        AVLTreeTestAccess::CheckThread(*result, Order::LKP);
        CheckAllThreads(*result);
    }
    Tree moved(std::move(source));
    CHECK(source.Empty());
    CHECK_EQUAL((source.IsThreaded()), (false));
    CHECK(moved.IsThreaded());
    AVLTreeTestAccess::CheckThread(moved, Order::KPL);
    source.Insert(100);
    source.Thread();
    source = std::move(moved); // Destroys a different, threaded destination.
    CHECK(moved.Empty());
    CHECK_EQUAL((moved.IsThreaded()), (false));
    AVLTreeTestAccess::CheckThread(source, Order::KPL);
    auto* self = &source;
    source = std::move(*self);
    AVLTreeTestAccess::CheckThread(source, Order::KPL);
    while (!source.Empty()) source.Remove(AVLTreeTestAccess::Root(source));
    for (auto* result : {&mapped, &filtered, &subtree, &restored}) CheckAllThreads(*result);
    moved.Thread();
    source = std::move(moved);
    CHECK(source.Empty() && source.IsThreaded());
    source.TraverseThreaded([](int) { CHECK(false); });

    CHECK_EQUAL((Tracked::alive), (0));
    {
        AVLTree<Tracked, Tracked> tracked;
        for (int x : {3, 1, 4, 2}) tracked.Insert(Tracked(x));
        tracked.Thread();
        CHECK_EQUAL((Tracked::alive), (8));
        tracked.Remove(Tracked(3));
        tracked.Thread();
        auto transferred = std::move(tracked);
        CHECK_EQUAL((Tracked::alive), (6));
        transferred.TraverseThreaded([](const Tracked&) {});
    }
    CHECK_EQUAL((Tracked::alive), (0));
}

void StructureTraversal() {
    AVLTree<int, int> tree;
    tree.TraverseStructure([](int, std::size_t, char) { CHECK(false); });
    for (int value : {3, 2, 1}) tree.Insert(value);
    tree.Thread(Order::PLK);
    std::vector<int> values;
    std::vector<std::size_t> depths;
    std::string sides;
    const auto before = tree.ToString();
    const auto& view = tree;
    view.TraverseStructure([&](const int& value, std::size_t depth, char side) {
        values.push_back(value); depths.push_back(depth); sides += side;
    });
    CHECK_EQUAL((values), (std::vector<int>({2, 1, 3})));
    CHECK_EQUAL((depths), (std::vector<std::size_t>({0, 1, 1})));
    CHECK_EQUAL((sides), ("KLP"));
    CHECK(tree.ToString() == before && tree.IsThreaded());
    AVLTreeTestAccess::CheckThread(tree, Order::PLK);
    AVLTreeTestAccess::Check(tree);
    ExpectException([&] { tree.TraverseStructure([](int, std::size_t, char) { throw std::runtime_error("Ошибка функции обхода"); }); });
    CHECK_EQUAL((tree.ToString()), (before));
}
