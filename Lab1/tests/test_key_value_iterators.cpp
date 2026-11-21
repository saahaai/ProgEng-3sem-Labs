#include "TestCommon.h"
#include <algorithm>
#include <random>

struct Payload { std::string name; int year; };

void KeyValueRecords() {
    AVLTree<int, Payload> tree;
    CHECK(tree.Insert(20, Payload{"Анна", 2006}));
    CHECK(tree.Insert(10, Payload{"Борис", 2005}));
    CHECK(tree.Insert(30, Payload{"Вера", 2007}));
    CHECK(!tree.Insert(20, Payload{"Другая запись", 1999}));
    CHECK_EQUAL((tree.Find(20)->name), ("Анна"));
    CHECK_EQUAL((tree.Find(99)), (nullptr));
    tree.Find(20)->year = 2008;
    auto mapped = tree.Map([](const Payload& v) { return Payload{"Общее имя", v.year + 1}; });
    CHECK_EQUAL((mapped.Size()), (3));
    CHECK_EQUAL((mapped.Find(20)->year), (2009));
    CHECK_EQUAL((tree.Find(20)->year), (2008));
    auto selected = tree.Where([](int key, const Payload& v) { return key >= 20 && v.year >= 2007; });
    CHECK_EQUAL((selected.Size()), (2));
    CHECK_EQUAL((selected.Reduce(0, [](int sum, int key, const Payload&) { return sum + key; })), (50));
    auto copy = tree.Clone();
    CHECK_EQUAL((AVLTreeTestAccess::Root(copy)), (AVLTreeTestAccess::Root(tree)));
    copy.Find(20)->name = "Изменено";
    CHECK_EQUAL((tree.Find(20)->name), ("Анна"));
    CHECK(copy.Remove(10)); CHECK(tree.Contains(10));
    auto merged = tree.Merge(copy);
    CHECK_EQUAL((merged.Find(20)->name), ("Анна"));
    auto subtree = tree.ExtractSubtree(20);
    CHECK(tree.ContainsSubtree(subtree));
    CHECK(tree.Remove(20)); CHECK(subtree.Contains(20));
    for (const auto* result : {&tree, &copy, &mapped, &selected, &merged, &subtree})
        AVLTreeTestAccess::Check(*result);

    AVLTree<int,int> converted;
    CHECK(converted.Insert(1, 10));
    double incomingKey = 1.75;
    CHECK(!converted.Insert(incomingKey, 99));
    CHECK_EQUAL((converted.Size()), (1));
    CHECK_EQUAL((*converted.Find(1)), (10));
    struct InvalidKey {};
    static_assert(!IsOrderedKey<InvalidKey>::value);
    static_assert(IsOrderedKey<int>::value);
    static_assert(IsOrderedKey<std::string>::value);

}

template <TreeOrder O>
void CheckIteratorOrder(const AVLTree<int, std::string>& tree, const std::vector<int>& expected) {
    const auto first = tree.begin<O>(), last = tree.end<O>();
    auto iterator = first;
    std::vector<int> keys;
    for (; iterator != last; ++iterator) {
        keys.push_back(iterator->GetKey());
        CHECK_EQUAL((iterator->GetValue()), (std::to_string(iterator->GetKey())));
    }
    CHECK_EQUAL((keys), (expected));
    CHECK(first == tree.begin<O>());
    if (first != last) {
        auto next = first;
        const auto old = next++;
        CHECK(old == first);
        CHECK(next != first);
        CHECK_EQUAL(((*old).GetKey()), (expected.front()));
    }
    ExpectInvalid([&] { (void)*last; });
    ExpectInvalid([&] { ++iterator; });
    std::vector<int> recursive;
    auto reference = [&](auto&& self, const auto* node) -> void {
        if (!node) return;
        constexpr bool reverse = O == TreeOrder::KPL || O == TreeOrder::PKL || O == TreeOrder::PLK;
        if constexpr (O == TreeOrder::KLP || O == TreeOrder::KPL) recursive.push_back(node->GetEntry().GetKey());
        self(self, reverse ? node->GetRight() : node->GetLeft());
        if constexpr (O == TreeOrder::LKP || O == TreeOrder::PKL) recursive.push_back(node->GetEntry().GetKey());
        self(self, reverse ? node->GetLeft() : node->GetRight());
        if constexpr (O == TreeOrder::LPK || O == TreeOrder::PLK) recursive.push_back(node->GetEntry().GetKey());
    };
    reference(reference, tree.GetRoot());
    CHECK_EQUAL((recursive), (expected));
}

void TreeIterators() {
    using Tree = AVLTree<int, std::string>;
    static_assert(!std::is_same_v<Tree::KLPIterator, Tree::KPLIterator>);
    static_assert(std::is_same_v<decltype(std::declval<Tree::LKPIterator>()->GetKey()), const int&>);
    static_assert(std::is_same_v<decltype(*std::declval<Tree::LKPIterator>()), const Tree::Entry&>);
    Tree tree;
    for (int key : {4, 2, 6, 1, 3, 5, 7}) tree.Insert(key, std::to_string(key));
    CheckIteratorOrder<TreeOrder::KLP>(tree, {4,2,1,3,6,5,7});
    CheckIteratorOrder<TreeOrder::KPL>(tree, {4,6,7,5,2,3,1});
    CheckIteratorOrder<TreeOrder::LKP>(tree, {1,2,3,4,5,6,7});
    CheckIteratorOrder<TreeOrder::LPK>(tree, {1,3,2,5,7,6,4});
    CheckIteratorOrder<TreeOrder::PKL>(tree, {7,6,5,4,3,2,1});
    CheckIteratorOrder<TreeOrder::PLK>(tree, {7,5,6,3,1,2,4});
    tree.Thread(TreeOrder::KPL);
    CheckIteratorOrder<TreeOrder::LKP>(tree, {1,2,3,4,5,6,7});
    AVLTreeTestAccess::CheckThread(tree, TreeOrder::KPL);
    Tree empty;
    CheckIteratorOrder<TreeOrder::KLP>(empty, {});
    CheckIteratorOrder<TreeOrder::KPL>(empty, {});
    CheckIteratorOrder<TreeOrder::LKP>(empty, {});
    CheckIteratorOrder<TreeOrder::LPK>(empty, {});
    CheckIteratorOrder<TreeOrder::PKL>(empty, {});
    CheckIteratorOrder<TreeOrder::PLK>(empty, {});
    Tree single; single.Insert(1, "1");
    CheckIteratorOrder<TreeOrder::LPK>(single, {1});
    int sum = 0;
    for (const auto& entry : tree) sum += entry.GetKey();
    CHECK_EQUAL((sum), (28));
    for (int key = 8; key < 300; ++key) tree.Insert(key, std::to_string(key));
    for (int key = 2; key < 300; key += 2) tree.Remove(key);
    std::vector<int> expected;
    tree.Traverse(TreeOrder::PLK, [&](int key, const std::string&) { expected.push_back(key); });
    CheckIteratorOrder<TreeOrder::PLK>(tree, expected);
}

void KeyValueTextAndClone() {
    AVLTree<int, std::string> tree;
    tree.Insert(2, "корень"); tree.Insert(1, ""); tree.Insert(3, "x=,#{}\n");
    tree.Thread(TreeOrder::PLK);
    for (const std::string format : {"{К}(Л)[П]", "[П](Л){К}", "ЛКП"}) {
        auto restored = RoundTrip(tree, format);
        CHECK_EQUAL((*restored.Find(3)), ("x=,#{}\n"));
    }
    auto pairs = AVLTree<int, std::string>::FromParentPairs("(1:1=0:,1:2)(1:2=4:root,#)(1:3=3:end,1:2)");
    CHECK_EQUAL((*pairs.Find(1)), (""));
    CHECK_EQUAL((*pairs.Find(2)), ("root"));
    AVLTreeTestAccess::Check(pairs);
    ExpectInvalid([] { AVLTree<int, std::string>::FromParentPairs("(1:1=0:,#)(1:1=1:x,1:1)"); });
    auto copy = tree.Clone();
    CHECK_EQUAL((copy.ToString()), (tree.ToString()));
    CHECK(!copy.IsThreaded());
    AVLTreeTestAccess::CheckThread(tree, TreeOrder::PLK);
    AVLTree<int, Tracked> tracked;
    for (int key : {2,1,3}) tracked.Insert(key, Tracked(key));
    for (int budget : {0,1,2}) {
        Tracked::copiesBeforeThrow = budget;
        ExpectException([&] { tracked.Clone(); });
        Tracked::copiesBeforeThrow = -1;
        CHECK_EQUAL((Tracked::alive), (3));
        AVLTreeTestAccess::Check(tracked);
    }
    AVLTree<int, UnqPtr<int>> owners;
    CHECK(owners.Insert(1, MakeUnq<int>(42)));
    CHECK_EQUAL((**owners.Find(1)), (42));
    CHECK(owners.Remove(1));
}

class ShuffledTraversal {
    using Node = AVLTree<int, std::string>::Node;
    std::vector<const Node*> nodes_;
    std::size_t position_ = 0;
    void Collect(const Node* node) {
        if (!node) return;
        nodes_.push_back(node);
        Collect(node->GetLeft());
        Collect(node->GetRight());
    }
public:
    ShuffledTraversal() = default;
    explicit ShuffledTraversal(const Node* root) {
        Collect(root);
        std::mt19937 random(1729);
        std::shuffle(nodes_.begin(), nodes_.end(), random);
    }
    const Node* Current() const { return position_ < nodes_.size() ? nodes_[position_] : nullptr; }
    void Advance() { ++position_; }
};

void CustomTraversal() {
    using Tree = AVLTree<int,std::string>;
    Tree tree;
    for (int key : {4,2,6,1,3,5,7}) tree.Insert(key,std::to_string(key));
    ShuffledTraversal strategy(tree.GetRoot());
    auto iterator = tree.Iterate(strategy);
    auto copy = iterator;
    const int first = iterator->GetKey();
    ++iterator;
    CHECK_EQUAL((copy->GetKey()), (first));
    std::vector<int> order;
    tree.Traverse(strategy,[&](int key,const std::string&) { order.push_back(key); });
    auto sorted = order;
    std::sort(sorted.begin(),sorted.end());
    CHECK_EQUAL((sorted), (std::vector<int>({1,2,3,4,5,6,7})));
    CHECK_NOT_EQUAL((order), (sorted));
    std::vector<int> calls;
    auto mapped = tree.Map([&](const std::string& value) { calls.push_back(std::stoi(value)); return value+"!"; },strategy);
    CHECK_EQUAL((calls), (order));
    CHECK_EQUAL((*mapped.Find(4)), ("4!"));
    calls.clear();
    auto filtered = tree.Where([&](int key,const std::string&) { calls.push_back(key); return key%2 == 0; },strategy);
    CHECK_EQUAL((calls), (order));
    CHECK_EQUAL((filtered.Size()), (3));
    const auto folded = tree.Reduce(std::vector<int>{},[](std::vector<int> acc,int key,const std::string&) { acc.push_back(key); return acc; },strategy);
    CHECK_EQUAL((folded), (order));
    ShuffledTraversal empty;
    tree.Traverse(empty,[](int,const std::string&) { CHECK(false); });
    CHECK(tree.Map([](const std::string& x) { return x; },empty).Empty());
    tree.Thread(TreeOrder::KPL);
    tree.Traverse(strategy,[](int,const std::string&) {});
    AVLTreeTestAccess::CheckThread(tree,TreeOrder::KPL);
}
