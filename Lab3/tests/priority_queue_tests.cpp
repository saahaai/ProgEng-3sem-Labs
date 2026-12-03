#include "../core/PriorityQueue.h"

#include <cstdlib>
#include <iostream>
#include <queue>
#include <random>
#include <stdexcept>
#include <string>

namespace {

void Check(bool condition, const char* expression, int line) {
    if (!condition) {
        throw std::runtime_error("line " + std::to_string(line) + ": " + expression);
    }
}

#define CHECK(expression) Check((expression), #expression, __LINE__)

template <typename Action>
void ExpectEmpty(Action action) {
    try {
        action();
    } catch (const EmptyContainerException&) {
        return;
    }
    throw std::runtime_error("expected EmptyContainerException");
}

void EmptyAndSingle() {
    PriorityQueue<int> queue;
    CHECK(queue.IsEmpty() && queue.GetSize() == 0);
    ExpectEmpty([&] { queue.Top(); });
    ExpectEmpty([&] { queue.Pop(); });
    queue.Push(42);
    CHECK(!queue.IsEmpty() && queue.GetSize() == 1 && queue.Top() == 42);
    queue.Pop();
    CHECK(queue.IsEmpty() && queue.GetSize() == 0);
    ExpectEmpty([&] { queue.Top(); });
    ExpectEmpty([&] { queue.Pop(); });
}

template <typename Compare, std::size_t N>
void CheckOrdering(PriorityQueue<int, Compare> queue, const int (&expected)[N]) {
    for (int value : {5, 1, 8, -3, 2, 1, 9, 0, -3, 7}) {
        queue.Push(value);
    }
    CHECK(queue.GetSize() == static_cast<int>(N));
    for (int value : expected) {
        CHECK(queue.Top() == value);
        queue.Pop();
    }
    CHECK(queue.IsEmpty());
}

void Interleaved() {
    PriorityQueue<int> queue;
    queue.Push(5);
    queue.Push(queue.Top());
    queue.Push(2);
    CHECK(queue.Top() == 2);
    queue.Pop();
    CHECK(queue.Top() == 5);
    queue.Push(7);
    queue.Pop();
    CHECK(queue.Top() == 5);
    queue.Push(1);
    CHECK(queue.Top() == 1);
    queue.Pop();
    CHECK(queue.GetSize() == 2 && queue.Top() == 5);
    queue.Pop();
    CHECK(queue.Top() == 7);
    queue.Pop();
    CHECK(queue.IsEmpty());
    queue.Push(9);
    CHECK(queue.Top() == 9);
}

struct Job {
    int priority = 0;
    std::string name;
};

struct JobPriority {
    explicit JobPriority(bool highestFirst) : highestFirst(highestFirst) {}

    bool operator()(const Job& a, const Job& b) const {
        return highestFirst ? a.priority > b.priority : a.priority < b.priority;
    }

    bool highestFirst;
};

void CustomComparator() {
    for (bool highestFirst : {false, true}) {
        PriorityQueue<Job, JobPriority> queue(JobPriority{highestFirst});
        const Job middle{2, "middle"};
        queue.Push(middle);
        queue.Push({3, "high"});
        queue.Push({1, "low"});
        const auto& view = queue;
        CHECK(view.Top().name == (highestFirst ? "high" : "low"));
        queue.Pop();
        CHECK(view.Top().name == "middle");
        queue.Pop();
        CHECK(view.Top().name == (highestFirst ? "low" : "high"));
        queue.Pop();
        CHECK(queue.IsEmpty());
    }
}

template<typename Compare, typename StandardCompare>
void CompareWithStandard(StandardCompare compare) {
    constexpr unsigned seed = 44017;
    std::mt19937 random(seed);
    PriorityQueue<int, Compare> queue;
    std::priority_queue<int, std::vector<int>, StandardCompare> expected(compare);
    for (int i = 0; i < 16000; ++i) {
        const int value = static_cast<int>(random() % 257) - 128;
        queue.Push(value);
        expected.push(value);
    }
    const auto pop = [&](int step) {
        if (queue.IsEmpty() || queue.Top() != expected.top()) {
            throw std::runtime_error("heap mismatch, seed " + std::to_string(seed) +
                                     ", step " + std::to_string(step));
        }
        queue.Pop();
        expected.pop();
        CHECK(queue.GetSize() == static_cast<int>(expected.size()));
    };
    for (int i = 0; i < 32000; ++i) {
        if ((random() % 2) == 0 && !expected.empty()) {
            pop(i);
        } else {
            const int value = static_cast<int>(random() % 257) - 128;
            queue.Push(value);
            expected.push(value);
        }
    }
    for (int i = 32000; !expected.empty(); ++i) {
        pop(i);
    }
    CHECK(queue.IsEmpty());
}

} // namespace

int main() {
    try {
        EmptyAndSingle();
        const int ascending[] = {-3, -3, 0, 1, 1, 2, 5, 7, 8, 9};
        const int descending[] = {9, 8, 7, 5, 2, 1, 1, 0, -3, -3};
        CheckOrdering(PriorityQueue<int>{}, ascending);
        CheckOrdering(PriorityQueue<int, std::greater<int>>{}, descending);
        Interleaved();
        CustomComparator();
        CompareWithStandard<std::less<int>>(std::greater<int>{});
        CompareWithStandard<std::greater<int>>(std::less<int>{});
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
