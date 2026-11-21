#include "TestCommon.h"

#include <random>
#include <set>

void SubtreeExtraction() {
    const AVLTree<int, int> empty;
    auto missing = empty.ExtractSubtree(1);
    CHECK(missing.Empty());
    AVLTreeTestAccess::Check(missing);

    AVLTree<int, int> tree;
    for (int value : {8, 3, 12, 2, 5, 10, 14, 1, 4, 6, 9, 11, 13, 15}) {
        CHECK(tree.Insert(value));
    }
    const auto before = Values(tree, Order::KLP);
    auto leaf = tree.ExtractSubtree(1);
    auto internal = tree.ExtractSubtree(3);
    auto whole = tree.ExtractSubtree(8);
    missing = tree.ExtractSubtree(99);
    CHECK_EQUAL((Values(leaf)), (std::vector<int>({1})));
    CHECK_EQUAL((Values(internal, Order::KLP)), (std::vector<int>({3, 2, 1, 5, 4, 6})));
    CHECK_EQUAL((Values(internal)), (std::vector<int>({1, 2, 3, 4, 5, 6})));
    CHECK_EQUAL((Values(whole, Order::KLP)), (before));
    CHECK(missing.Empty());
    CHECK_EQUAL((Values(tree, Order::KLP)), (before));
    AVLTreeTestAccess::Check(tree);
    AVLTreeTestAccess::Check(leaf);
    AVLTreeTestAccess::Check(internal);
    AVLTreeTestAccess::Check(whole);
    AVLTreeTestAccess::Check(missing);

    CHECK(internal.Remove(1));
    CHECK(tree.Contains(1));
    CHECK(tree.Remove(6));
    CHECK(internal.Contains(6));
    CHECK(whole.Contains(6));
    AVLTreeTestAccess::Check(tree);
    AVLTreeTestAccess::Check(internal);
    AVLTreeTestAccess::Check(whole);

    auto survivor = [] {
        const auto local = MakeTraversalTree();
        return local.ExtractSubtree(2);
    }();
    CHECK_EQUAL((Values(survivor, Order::KLP)), (std::vector<int>({2, 1, 3})));
    AVLTreeTestAccess::Check(survivor);
}

void SubtreeMatching() {
    const AVLTree<int, int> empty;
    const auto tree = MakeTraversalTree();
    CHECK(empty.ContainsSubtree(empty));
    CHECK(tree.ContainsSubtree(empty));
    CHECK(!empty.ContainsSubtree(tree));
    CHECK(tree.ContainsSubtree(tree));
    CHECK(tree.ContainsSubtree(tree.ExtractSubtree(2)));

    AVLTree<int, int> leaf;
    CHECK(leaf.Insert(1));
    CHECK(tree.ContainsSubtree(leaf));
    CHECK(leaf.Insert(3));
    CHECK(!tree.ContainsSubtree(leaf));

    AVLTree<int, int> source;
    AVLTree<int, int> same;
    AVLTree<int, int> differentShape;
    AVLTree<int, int> differentValues;
    AVLTree<int, int> pruned;
    for (int value : {8, 3, 12, 2, 5, 10, 14, 1, 4, 6, 9, 11, 13, 15}) {
        CHECK(source.Insert(value));
    }
    for (int value : {3, 2, 5, 1, 4, 6}) {
        CHECK(same.Insert(value));
    }
    for (int value : {3, 1, 5, 2, 4, 6}) {
        CHECK(differentShape.Insert(value));
    }
    for (int value : {3, 2, 5, 0, 4, 6}) {
        CHECK(differentValues.Insert(value));
    }
    for (int value : {3, 2, 5, 1, 4}) {
        CHECK(pruned.Insert(value));
    }
    CHECK_EQUAL((AVLTreeTestAccess::Root(same)), (AVLTreeTestAccess::Root(differentShape)));
    CHECK_EQUAL((Values(same)), (Values(differentShape)));
    CHECK_NOT_EQUAL((Values(same, Order::KLP)), (Values(differentShape, Order::KLP)));
    CHECK(source.ContainsSubtree(same));
    CHECK(!source.ContainsSubtree(differentShape));
    CHECK(!source.ContainsSubtree(differentValues));
    CHECK(!source.ContainsSubtree(pruned));
    CHECK(!same.ContainsSubtree(source));
    AVLTree<int, int> missingRoot;
    CHECK(missingRoot.Insert(99));
    CHECK(!source.ContainsSubtree(missingRoot));
    for (const auto* candidate : {&source, &same, &differentShape, &differentValues, &pruned}) {
        AVLTreeTestAccess::Check(*candidate);
    }
}

void SubtreeComparator() {
    AVLTree<Record, Record> tree;
    for (int key : {4, 2, 6, 1, 3, 5, 7}) {
        CHECK(tree.Insert({key, "stored"}));
    }
    auto extracted = tree.ExtractSubtree({6, "different text"});
    CHECK_EQUAL((extracted.Size()), (3));
    CHECK_EQUAL((extracted.Reduce(std::string(), [](std::string result, const Record& record) {
        CHECK_EQUAL((record.text), ("stored"));
        return result + std::to_string(record.key);
    })), ("765"));
    CHECK(tree.ContainsSubtree(extracted));

    AVLTree<Record, Record> equivalent;
    for (int key : {6, 5, 7}) {
        CHECK(equivalent.Insert({key, "other payload"}));
    }
    CHECK(tree.ContainsSubtree(equivalent));
    CHECK(extracted.ContainsSubtree(equivalent));
    auto missing = tree.ExtractSubtree({99, ""});
    CHECK(missing.Empty());
    AVLTreeTestAccess::Check(tree);
    AVLTreeTestAccess::Check(extracted);
    AVLTreeTestAccess::Check(equivalent);
    AVLTreeTestAccess::Check(missing);
}

void SubtreeExceptions() {
    CHECK_EQUAL((Tracked::alive), (0));
    {
        AVLTree<Tracked, Tracked> tree;
        for (int key : {4, 2, 6, 1, 3, 5, 7}) {
            CHECK(tree.Insert(Tracked(key)));
        }
        const Tracked root(4);
        for (int budget : {0, 1, 2, 4, 6}) {
            Tracked::copiesBeforeThrow = budget;
            ExpectException([&] { tree.ExtractSubtree(root); });
            Tracked::copiesBeforeThrow = -1;
            CHECK_EQUAL((Tracked::alive), (15));
            CHECK_EQUAL((tree.Size()), (7));
            std::vector<int> keys;
            tree.Traverse(AVLTree<Tracked, Tracked>::Order::KLP,
                          [&](const Tracked& value) { keys.push_back(value.key); });
            CHECK_EQUAL((keys), (std::vector<int>({4, 2, 1, 3, 6, 5, 7})));
            AVLTreeTestAccess::Check(tree);
        }
        {
            auto copy = tree.ExtractSubtree(root);
            CHECK_EQUAL((Tracked::alive), (29));
            CHECK_EQUAL((copy.Size()), (7));
            AVLTreeTestAccess::Check(copy);
            Tracked::throwOnCopy = true;
            CHECK(tree.ContainsSubtree(copy));
            Tracked::throwOnCopy = false;
        }
        CHECK_EQUAL((Tracked::alive), (15));
    }
    CHECK_EQUAL((Tracked::alive), (0));

    int remaining = 1000;
    AVLTree<ThrowingKey, int> tree;
    ThrowingKey::remaining = &remaining;
    for (int value : {4, 2, 6, 1, 3, 5, 7}) {
        CHECK(tree.Insert(value, value));
    }
    auto subtree = tree.ExtractSubtree(2);
    for (int budget : {0, 3}) {
        remaining = budget;
        ExpectException([&] { tree.ContainsSubtree(subtree); });
        remaining = 1000;
        CHECK_EQUAL((tree.Size()), (7));
        CHECK_EQUAL((subtree.Size()), (3));
        AVLTreeTestAccess::Check(tree);
        AVLTreeTestAccess::Check(subtree);
    }
    remaining = 0;
    ExpectException([&] { tree.ExtractSubtree(2); });
    remaining = 1000;
    AVLTreeTestAccess::Check(tree);
}

void CheckMergeContents(const AVLTree<int, int>& tree, const std::set<int>& expected) {
    CHECK_EQUAL((Values(tree)), (std::vector<int>(expected.begin(), expected.end())));
    CHECK_EQUAL((tree.Size()), (expected.size()));
    AVLTreeTestAccess::Check(tree);
}

void MergeCasesAndIndependence() {
    const std::vector<std::pair<std::vector<int>, std::vector<int>>> cases = {
        {{}, {}}, {{}, {3, 1, 2}}, {{3, 1, 2}, {}},
        {{1, 3, 5}, {2, 4, 6}}, {{1, 2, 3}, {2, 3, 4}},
        {{4, 2, 6, 1, 3, 5, 7}, {1, 2, 3, 4, 5, 6, 7}}
    };
    for (const auto& test : cases) {
        TestReport::Input("Первое дерево", test.first, "второе дерево", test.second);
        AVLTree<int, int> left, right;
        std::set<int> leftValues(test.first.begin(), test.first.end());
        std::set<int> rightValues(test.second.begin(), test.second.end());
        for (int x : test.first) left.Insert(x);
        for (int x : test.second) right.Insert(x);
        CheckMergeContents(left, leftValues);
        CheckMergeContents(right, rightValues);
        const auto leftShape = left.ToString(), rightShape = right.ToString();
        auto expected = leftValues;
        expected.insert(rightValues.begin(), rightValues.end());
        const auto& constLeft = left;
        auto result = constLeft.Merge(right);
        CheckMergeContents(result, expected);
        CHECK_EQUAL((result.IsThreaded()), (false));
        CheckMergeContents(left, leftValues);
        CheckMergeContents(right, rightValues);
        CHECK(left.ToString() == leftShape && right.ToString() == rightShape);
        auto self = constLeft.Merge(constLeft);
        CheckMergeContents(self, leftValues);
        CHECK_EQUAL((self.IsThreaded()), (false));
        CHECK_EQUAL((left.ToString()), (leftShape));

        result.Insert(100);
        expected.insert(100);
        CheckMergeContents(result, expected);
        CheckMergeContents(left, leftValues);
        CheckMergeContents(right, rightValues);
        left.Insert(-100);
        leftValues.insert(-100);
        CheckMergeContents(left, leftValues);
        right.Insert(200);
        rightValues.insert(200);
        CheckMergeContents(right, rightValues);
        CheckMergeContents(result, expected);
        while (!left.Empty()) {
            const int root = AVLTreeTestAccess::Root(left);
            CHECK(left.Remove(root));
            leftValues.erase(root);
            CheckMergeContents(left, leftValues);
            CheckMergeContents(result, expected);
        }
        while (!right.Empty()) {
            const int root = AVLTreeTestAccess::Root(right);
            CHECK(right.Remove(root));
            rightValues.erase(root);
            CheckMergeContents(right, rightValues);
            CheckMergeContents(result, expected);
        }
        CheckMergeContents(left, {});
        CheckMergeContents(right, {});
        CheckMergeContents(result, expected);
        CheckMergeContents(self, std::set<int>(test.first.begin(), test.first.end()));
        result.Thread();
        AVLTreeTestAccess::CheckThread(result, Order::LKP);
    }
}

void MergeComparatorAndThreads() {
    using Tree = AVLTree<Record, Record>;
    Tree left, right;
    for (int x : {1, 3, 5}) left.Insert(Record{x, "left"});
    for (int x : {2, 3, 4}) right.Insert(Record{x, "right"});
    auto result = left.Merge(right);
    std::vector<int> keys;
    result.Traverse(Tree::Order::LKP, [&](const Record& value) {
        keys.push_back(value.key);
        if (value.key == 3) CHECK_EQUAL((value.text), ("left"));
    });
    CHECK_EQUAL((keys), (std::vector<int>({5, 4, 3, 2, 1})));
    CHECK_EQUAL((result.Size()), (5));
    CHECK(left.Size() == 3 && right.Size() == 3);
    CHECK_EQUAL((result.IsThreaded()), (false));
    for (const auto* tree : {&left, &right, &result}) AVLTreeTestAccess::Check(*tree);

    for (int mask = 0; mask < 4; ++mask) {
        auto a = MakeTraversalTree();
        AVLTree<int, int> b;
        for (int x : {4, 8, 9}) b.Insert(x);
        if (mask & 1) a.Thread(Order::KPL);
        if (mask & 2) b.Thread(Order::LPK);
        const auto aShape = a.ToString(), bShape = b.ToString();
        TestReport::Input("Слияние A", Values(a), "B", Values(b));
        auto merged = a.Merge(b);
        CheckMergeContents(merged, {1, 2, 3, 4, 5, 6, 7, 8, 9});
        CHECK_EQUAL((merged.IsThreaded()), (false));
        AVLTreeTestAccess::CheckThread(merged, Order::LKP);
        CHECK_EQUAL((a.IsThreaded()), (bool(mask & 1)));
        CHECK_EQUAL((b.IsThreaded()), (bool(mask & 2)));
        CHECK(a.ToString() == aShape && b.ToString() == bShape);
        AVLTreeTestAccess::CheckThread(a, Order::KPL);
        AVLTreeTestAccess::CheckThread(b, Order::LPK);
        CheckMergeContents(a, {1, 2, 3, 4, 5, 6, 7});
        CheckMergeContents(b, {4, 8, 9});
        auto self = a.Merge(a);
        CheckMergeContents(self, {1, 2, 3, 4, 5, 6, 7});
        CHECK_EQUAL((self.IsThreaded()), (false));
        AVLTreeTestAccess::CheckThread(a, Order::KPL);
        CheckAllThreads(merged);
    }
}

void MergeExceptionsAndCleanup() {
    CHECK_EQUAL((Tracked::alive), (0));
    int remaining = 100000;
    Tracked::comparisonsRemaining = &remaining;
    using Tree = AVLTree<Tracked, Tracked>;
    {
        Tree left, right;
        for (int x : {1, 3, 5}) left.Insert(Tracked(x));
        for (int x : {2, 3, 4, 6}) right.Insert(Tracked(x));
        left.Thread(Tree::Order::KPL);
        right.Thread(Tree::Order::LPK);
        auto checkSources = [&] {
            CHECK_EQUAL((Tracked::alive), (14));
            CHECK(left.Size() == 3 && right.Size() == 4);
            std::vector<int> a, b;
            left.Traverse(Tree::Order::LKP, [&](const Tracked& v) { a.push_back(v.key); });
            right.Traverse(Tree::Order::LKP, [&](const Tracked& v) { b.push_back(v.key); });
            CHECK_EQUAL((a), (std::vector<int>({1, 3, 5})));
            CHECK_EQUAL((b), (std::vector<int>({2, 3, 4, 6})));
            CHECK(left.IsThreaded() && right.IsThreaded());
            AVLTreeTestAccess::Check(left);
            AVLTreeTestAccess::Check(right);
            AVLTreeTestAccess::CheckThread(left, Tree::Order::KPL);
            AVLTreeTestAccess::CheckThread(right, Tree::Order::LPK);
        };
        for (int budget = 0; budget < 6; ++budget) {
            Tracked::copiesBeforeThrow = budget;
            ExpectException([&] { auto partial = left.Merge(right); });
            Tracked::copiesBeforeThrow = -1;
            checkSources();
        }
        // Fail at every comparison, including after entering the right operand.
        bool succeeded = false;
        for (int budget = 0; budget < 1000; ++budget) {
            remaining = budget;
            try {
                auto merged = left.Merge(right);
                remaining = 100000;
                CHECK_EQUAL((merged.Size()), (6));
                CHECK_EQUAL((merged.IsThreaded()), (false));
                CHECK_EQUAL((Tracked::alive), (26));
                std::vector<int> keys;
                merged.Traverse(Tree::Order::LKP, [&](const Tracked& v) { keys.push_back(v.key); });
                CHECK_EQUAL((keys), (std::vector<int>({1, 2, 3, 4, 5, 6})));
                AVLTreeTestAccess::Check(merged);
                succeeded = true;
            } catch (const std::runtime_error& error) {
                CHECK_EQUAL((std::string(error.what())), ("Ошибка сравнения при слиянии"));
            }
            remaining = 100000;
            checkSources();
            if (succeeded) break;
        }
        CHECK(succeeded);
    }
    CHECK_EQUAL((Tracked::alive), (0));
}

void MergeRandomized() {
    std::mt19937 random(1729);
    std::uniform_int_distribution<int> value(-100, 100), count(0, 150);
    for (int trial = 0; trial < 200; ++trial) {
        AVLTree<int, int> a, b;
        std::set<int> av, bv;
        const int n = count(random), m = count(random);
        TestReport::Input("Генератор", 1729, "испытание", trial, "размеры", n, m);
        for (int i = 0; i < n; ++i) {
            const int x = value(random);
            TestReport::Input("Генератор", 1729, "испытание", trial, "вставка в A", x);
            CHECK_EQUAL((a.Insert(x)), (av.insert(x).second));
            CheckMergeContents(a, av);
        }
        for (int i = 0; i < m; ++i) {
            const int x = value(random);
            TestReport::Input("Генератор", 1729, "испытание", trial, "вставка в B", x);
            CHECK_EQUAL((b.Insert(x)), (bv.insert(x).second));
            CheckMergeContents(b, bv);
        }
        if (trial % 2) a.Thread();
        if (trial % 3) b.Thread(Order::PLK);
        auto expected = av;
        expected.insert(bv.begin(), bv.end());
        TestReport::Input("Слияние A", Values(a), "B", Values(b));
        auto merged = a.Merge(b);
        CheckMergeContents(merged, expected);
        CHECK_EQUAL((merged.IsThreaded()), (false));
        CheckMergeContents(a, av);
        CheckMergeContents(b, bv);
        CHECK_EQUAL((a.IsThreaded()), (bool(trial % 2)));
        CHECK_EQUAL((b.IsThreaded()), (bool(trial % 3)));
        AVLTreeTestAccess::CheckThread(a, Order::LKP);
        AVLTreeTestAccess::CheckThread(b, Order::PLK);
    }
}
