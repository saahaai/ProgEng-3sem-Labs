#ifndef LAB1_TREE_ITERATORS_H
#define LAB1_TREE_ITERATORS_H

#include "exceptions.h"
#include <cstddef>
#include <iterator>
#include <limits>
#include <utility>

enum class TreeOrder { KLP, KPL, LKP, LPK, PKL, PLK };
template <typename Node, TreeOrder Order>
class DepthFirstTraversal {
    static_assert(Order >= TreeOrder::KLP && Order <= TreeOrder::PLK, "Недопустимый порядок обхода");
    class Frame {
        friend class DepthFirstTraversal;
        const Node* node = nullptr;
        unsigned step = 0;
        char side = 'K';
    };
    static constexpr std::size_t capacity = 2 * std::numeric_limits<std::size_t>::digits + 2;
    Frame stack_[capacity]{};
    std::size_t depth_ = 0;
    std::size_t currentDepth_ = 0;
    char currentSide_ = 'K';    
    const Node* current_ = nullptr;

    void Push(const Node* node, char side) {
        if (!node) return;
        if (depth_ == capacity)
            throw InvalidArgumentException("Итератор: превышена допустимая глубина AVL-дерева");
        auto& frame = stack_[depth_++];
        frame.node = node; frame.step = 0; frame.side = side;
    }
public:
    DepthFirstTraversal() = default;
    explicit DepthFirstTraversal(const Node* root) {
        Push(root, 'K');
        Advance();
    }
    const Node* Current() const noexcept { return current_; }
    std::size_t GetDepth() const noexcept { return currentDepth_; }
    char GetSide() const noexcept { return currentSide_; }
    void Advance() {
        current_ = nullptr;
        constexpr bool reverse = Order == TreeOrder::KPL || Order == TreeOrder::PKL || Order == TreeOrder::PLK;
        constexpr unsigned emit = Order == TreeOrder::KLP || Order == TreeOrder::KPL ? 0
                                : Order == TreeOrder::LKP || Order == TreeOrder::PKL ? 2 : 4;
        while (depth_) {
            auto& frame = stack_[depth_ - 1];
            const auto* node = frame.node;
            const unsigned step = frame.step++;
            if (step == emit) {
                current_ = node;
                currentDepth_ = depth_ - 1;
                currentSide_ = frame.side;
                return;
            }
            if (step == 1) Push(reverse ? node->GetRight() : node->GetLeft(), reverse ? 'P' : 'L');
            else if (step == 3) Push(reverse ? node->GetLeft() : node->GetRight(), reverse ? 'L' : 'P');
            else if (step == 5) --depth_;
        }
    }
};

template <typename Node, typename Entry, typename Strategy>
class TraversalIterator {
    Strategy strategy_;
public:
    using iterator_category = std::forward_iterator_tag;
    using value_type = Entry;
    using difference_type = std::ptrdiff_t;
    using pointer = const Entry*;
    using reference = const Entry&;

    TraversalIterator() = default;
    explicit TraversalIterator(Strategy strategy) : strategy_(std::move(strategy)) {}
    const Node* GetNode() const { return strategy_.Current(); }
    std::size_t GetDepth() const { return strategy_.GetDepth(); }
    char GetSide() const { return strategy_.GetSide(); }
    reference operator*() const {
        if (!GetNode()) throw InvalidArgumentException("Итератор: разыменование конца обхода");
        return GetNode()->GetEntry();
    }
    pointer operator->() const { return &**this; }
    TraversalIterator& operator++() {
        if (!GetNode()) throw InvalidArgumentException("Итератор: продвижение за конец обхода");
        strategy_.Advance(); return *this;
    }
    TraversalIterator operator++(int) { auto previous = *this; ++*this; return previous; }
    friend bool operator==(const TraversalIterator& a, const TraversalIterator& b) { return a.GetNode() == b.GetNode(); }
    friend bool operator!=(const TraversalIterator& a, const TraversalIterator& b) { return !(a == b); }
};

template <typename Node, typename Entry, TreeOrder Order>
using TreeIterator = TraversalIterator<Node, Entry, DepthFirstTraversal<Node, Order>>;
#endif
