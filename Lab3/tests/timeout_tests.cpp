#include "../core/application/TimeoutAnalyzer.h"
#include "../core/application/TimeoutGraphGenerator.h"

#include <algorithm>
#include <initializer_list>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

namespace {

using namespace timeout_analysis;

#define CHECK(condition) do { if (!(condition)) throw std::runtime_error( +    "line " + std::to_string(__LINE__) + ": " #condition); } while (false)

template<typename Action>
void ExpectInvalid(const Action& action) {
    try {
        action();
    } catch (const InvalidArgumentException&) {
        return;
    }
    throw std::runtime_error("expected InvalidArgumentException");
}

void CheckConflicts(const DynamicArray<TimeoutConflict>& actual,
                    std::initializer_list<TimeoutConflict> expected) {
    CHECK(static_cast<std::size_t>(actual.GetSize()) == expected.size());
    std::vector<TimeoutConflict> observed;
    for (int i = 0; i < actual.GetSize(); ++i) {
        observed.push_back(actual.GetRef(i));
    }
    const auto equal = [](const TimeoutConflict& a, const TimeoutConflict& b) {
        return a.handler.Lock().Get() == b.handler.Lock().Get() &&
               a.incoming.has_value() == b.incoming.has_value() &&
               (!a.incoming || a.incoming->Lock().Get() == b.incoming->Lock().Get()) &&
               a.outgoing.Lock().Get() == b.outgoing.Lock().Get() &&
               a.allowedTime == b.allowedTime &&
               a.outgoingBudget == b.outgoingBudget &&
               a.excess == b.excess;
    };
    CHECK(std::is_permutation(observed.begin(), observed.end(), expected.begin(), expected.end(), equal));
}

void DesignExample(bool array) {
    TimeoutGraph graph(true, array);
    const auto a = graph.AddNode({"A", 100});
    const auto b = graph.AddNode({"B", std::nullopt});
    const auto c = graph.AddNode({"C", std::nullopt});
    const auto d = graph.AddNode({"D", std::nullopt});
    const auto e = graph.AddNode({"E", std::nullopt});
    const auto ab = graph.AddEdge(a, b, {50, 0, 0});
    const auto bc = graph.AddEdge(b, c, {200, 0, 0});
    const auto bd = graph.AddEdge(b, d, {20, 2, 5});
    graph.AddEdge(b, e, {30, 0, 0});

    const auto conflicts = AnalyzeTimeouts(graph);
    CheckConflicts(conflicts, {{b, ab, bc, 50, 200, 150}, {b, ab, bd, 50, 70, 20}});
    CHECK(graph.GetNodeCount() == 5 && graph.GetEdgeCount() == 4);
    CHECK(bd.Lock()->GetData().retries == 2);
    graph.SetEdgeData(bd, {20, 1, 10});
    CheckConflicts(AnalyzeTimeouts(graph), {{b, ab, bc, 50, 200, 150}});
    graph.SetEdgeData(bd, {20, 1, 11});
    const auto changed = AnalyzeTimeouts(graph);
    CheckConflicts(changed, {{b, ab, bc, 50, 200, 150}, {b, ab, bd, 50, 51, 1}});
}

void ConflictFree(bool array) {
    TimeoutGraph graph(true, array);
    CHECK(AnalyzeTimeouts(graph).GetSize() == 0);
    graph.AddNode({"isolated", 1});
    CHECK(AnalyzeTimeouts(graph).GetSize() == 0);
    const auto a = graph.AddNode({"A", 50});
    const auto b = graph.AddNode({"B", 50});
    const auto c = graph.AddNode({"C", std::nullopt});
    graph.AddEdge(a, b, {50, 0, 5});
    graph.AddEdge(b, c, {50, 0, 0});
    CHECK(AnalyzeTimeouts(graph).GetSize() == 0);
}

void AllPairs(bool array) {
    TimeoutGraph graph(true, array);
    const auto a = graph.AddNode({"A", 100});
    const auto b = graph.AddNode({"B", 70});
    const auto handler = graph.AddNode({"shared", 45});
    const auto first = graph.AddNode({"first", std::nullopt});
    const auto second = graph.AddNode({"second", std::nullopt});
    const auto low = graph.AddEdge(a, handler, {30, 2, 0});
    const auto middle = graph.AddEdge(a, handler, {50, 0, 0});
    graph.AddEdge(b, handler, {70, 0, 0});
    const auto shorter = graph.AddEdge(handler, first, {50, 0, 0});
    const auto parallel = graph.AddEdge(handler, first, {50, 0, 0});
    const auto longer = graph.AddEdge(handler, second, {70, 0, 0});

    const auto conflicts = AnalyzeTimeouts(graph);
    CheckConflicts(conflicts, {
        {handler, low, shorter, 30, 50, 20},
        {handler, std::nullopt, shorter, 45, 50, 5},
        {handler, low, parallel, 30, 50, 20},
        {handler, std::nullopt, parallel, 45, 50, 5},
        {handler, low, longer, 30, 70, 40},
        {handler, middle, longer, 50, 70, 20},
        {handler, std::nullopt, longer, 45, 70, 25},
    });

    graph.RemoveEdge(low);
    int expired = 0;
    int external = 0;
    for (int i = 0; i < conflicts.GetSize(); ++i) {
        const auto& incoming = conflicts.GetRef(i).incoming;
        if (!incoming) ++external;
        else if (incoming->Expired()) ++expired;
    }
    CHECK(expired == 3 && external == 3);
    CheckConflicts(AnalyzeTimeouts(graph), {
        {handler, std::nullopt, shorter, 45, 50, 5},
        {handler, std::nullopt, parallel, 45, 50, 5},
        {handler, middle, longer, 50, 70, 20},
        {handler, std::nullopt, longer, 45, 70, 25},
    });
}

void InvalidGraphs(bool array) {
    const TimeoutGraph undirected(false, array);
    ExpectInvalid([&] { AnalyzeTimeouts(undirected); });

    TimeoutGraph graph(true, array);
    const auto a = graph.AddNode({"A", 100});
    const auto b = graph.AddNode({"B", std::nullopt});
    ExpectInvalid([&] { AnalyzeTimeouts(graph); });
    const auto ab = graph.AddEdge(a, b, {50, 0, 0});
    const auto cycle = graph.AddEdge(b, a, {50, 0, 0});
    ExpectInvalid([&] { AnalyzeTimeouts(graph); });
    graph.RemoveEdge(cycle);

    for (int invalid : {0, -1}) {
        graph.SetNodeData(a, {"A", invalid});
        ExpectInvalid([&] { AnalyzeTimeouts(graph); });
        graph.SetNodeData(a, {"A", 100});
        graph.SetNodeData(b, {"B", invalid});
        ExpectInvalid([&] { AnalyzeTimeouts(graph); });
    }
    graph.SetNodeData(b, {"B", std::nullopt});
    for (const CallData invalid : {CallData{0, 0, 0}, CallData{-1, 0, 0},
                                   CallData{50, -1, 0}, CallData{50, 0, -1}}) {
        graph.SetEdgeData(ab, invalid);
        ExpectInvalid([&] { AnalyzeTimeouts(graph); });
    }
    graph.SetEdgeData(ab, {50, 0, 0});
    CHECK(AnalyzeTimeouts(graph).GetSize() == 0);
}

void LargeValues(bool array) {
    TimeoutGraph graph(true, array);
    const int max = std::numeric_limits<int>::max();
    const auto a = graph.AddNode({"A", max});
    const auto b = graph.AddNode({"B", std::nullopt});
    const auto ab = graph.AddEdge(a, b, {max, max, max});

    const auto conflicts = AnalyzeTimeouts(graph);
    const auto n = static_cast<std::int64_t>(max);
    CheckConflicts(conflicts, {{a, std::nullopt, ab, n, n * (2 * n + 1), 2 * n * n}});
}

std::string Snapshot(const TimeoutGraph& graph) {
    std::ostringstream result;
    graph.ForEachNode([&](const auto& handler) {
        const auto node = handler.Lock();
        const auto& data = node->GetData();
        if (node->GetInDegree() == 0) {
            CHECK(data.externalBudget && *data.externalBudget > 0);
        }
        result << data.name << ' ' << data.externalBudget.value_or(0) << '\n';
    });
    graph.ForEachEdge([&](const CallHandle& handle) {
        const auto edge = handle.Lock();
        const auto& data = edge->GetData();
        result << edge->GetFrom().Lock()->GetData().name << ' '
               << edge->GetTo().Lock()->GetData().name << ' '
               << data.timeout << ' ' << data.retries << ' ' << data.delay << '\n';
    });
    return result.str();
}

void Generation(bool array) {
    using Mode = TimeoutGenerationMode;
    TimeoutGenerationOptions options{10, array, 0.4, 321, Mode::Random};
    for (Mode mode : {Mode::Random, Mode::WithoutConflicts, Mode::WithConflicts}) {
        options.mode = mode;
        const auto graph = GenerateTimeoutGraph(options);
        const auto same = GenerateTimeoutGraph(options);
        CHECK(graph->IsDirected() && graph->GetNodeCount() == options.nodeCount);
        CHECK(Snapshot(*graph) == Snapshot(*same));
        CHECK(graph_algorithms::TopologicalSort(*graph).GetLength() == options.nodeCount);
        const auto conflicts = AnalyzeTimeouts(*graph);
        if (mode == Mode::WithoutConflicts) {
            CHECK(conflicts.GetSize() == 0);
        }
        if (mode == Mode::WithConflicts) {
            CHECK(conflicts.GetSize() > 0);
        }
    }

    options = {2, array, 1.0, 321, Mode::WithConflicts};
    const auto dense = GenerateTimeoutGraph(options);
    CHECK(dense->GetEdgeCount() == 1 && AnalyzeTimeouts(*dense).GetSize() == 1);
    options.density = 0.0;
    const auto fallback = GenerateTimeoutGraph(options);
    const auto root = fallback->GetNode(0);
    const auto target = fallback->GetNode(1);
    CHECK(fallback->GetEdgeCount() == 1);
    const auto outgoing = root.Lock()->GetOut(0);
    CHECK(outgoing.Lock()->GetTo().Lock().Get() == target.Lock().Get());
    const auto conflicts = AnalyzeTimeouts(*fallback);
    CheckConflicts(conflicts, {{root, std::nullopt, outgoing, 50, 100, 50}});
    for (int count : {0, 1}) {
        options.nodeCount = count;
        ExpectInvalid([&] { GenerateTimeoutGraph(options); });
    }
    options = {0, array, 0.0, 321, Mode::WithoutConflicts};
    CHECK(AnalyzeTimeouts(*GenerateTimeoutGraph(options)).GetSize() == 0);
    options.nodeCount = 1;
    CHECK(AnalyzeTimeouts(*GenerateTimeoutGraph(options)).GetSize() == 0);
    options.nodeCount = -1;
    ExpectInvalid([&] { GenerateTimeoutGraph(options); });
    options.nodeCount = 2;
    options.density = 1.1;
    ExpectInvalid([&] { GenerateTimeoutGraph(options); });
    options.density = 0.5;
    options.mode = static_cast<Mode>(-1);
    ExpectInvalid([&] { GenerateTimeoutGraph(options); });
}

struct TestCall {
    int from;
    int to;
    CallData data;
};

// The two edge indices identify the calls even when their endpoints and data match.
using ConflictKey = std::tuple<int, int, int, std::int64_t, std::int64_t, std::int64_t>;

std::vector<ConflictKey> ReferenceConflicts(const std::vector<std::optional<int>>& external,
                                            const std::vector<TestCall>& calls) {
    std::vector<ConflictKey> expected;
    for (int out = 0; out < static_cast<int>(calls.size()); ++out) {
        const auto& call = calls[out];
        std::int64_t budget = call.data.timeout;
        for (int attempt = 0; attempt < call.data.retries; ++attempt) {
            budget += call.data.delay;
            budget += call.data.timeout;
        }
        for (int in = 0; in < static_cast<int>(calls.size()); ++in) {
            const int allowed = calls[in].data.timeout;
            if (calls[in].to == call.from && budget > allowed) {
                expected.emplace_back(call.from, in, out, allowed, budget, budget - allowed);
            }
        }
        const auto allowed = external[call.from];
        if (allowed && budget > *allowed) {
            expected.emplace_back(call.from, -1, out, *allowed, budget, budget - *allowed);
        }
    }
    std::sort(expected.begin(), expected.end());
    return expected;
}

void RandomAnalysis(bool array) {
    constexpr unsigned seed = 72198;
    std::mt19937 random(seed);
    for (int sample = 0; sample < 80; ++sample) {
        try {
            const int size = 2 + static_cast<int>(random() % 9);
            std::vector<int> order(size);
            std::iota(order.begin(), order.end(), 0);
            std::shuffle(order.begin(), order.end(), random);
            std::vector<int> indegree(size);
            std::vector<std::optional<int>> external(size);
            std::vector<TestCall> calls;
            const auto time = [&] { return 1 + static_cast<int>(random() % 30); };
            const auto data = [&] { return CallData{time(), static_cast<int>(random() % 4), time() - 1}; };
            for (int from = 0; from < size; ++from) {
                for (int to = from + 1; to < size; ++to) {
                    const unsigned pick = random() % 6;
                    if (pick < 2) {
                        const auto value = data();
                        for (unsigned copy = 0; copy <= pick; ++copy) {
                            calls.push_back({order[from], order[to], value});
                            ++indegree[order[to]];
                        }
                    }
                }
            }
            std::shuffle(calls.begin(), calls.end(), random);
            TimeoutGraph graph(true, array);
            for (int i = 0; i < size; ++i) {
                if (indegree[i] == 0 || random() % 3 == 0) external[i] = time();
                graph.AddNode({std::to_string(i), external[i]});
            }
            std::vector<CallHandle> handles;
            for (const auto& call : calls) {
                handles.push_back(graph.AddEdge(graph.GetNode(call.from), graph.GetNode(call.to), call.data));
            }
            const auto indexOf = [&](const CallHandle& handle) {
                const auto edge = handle.Lock();
                CHECK(edge);
                const auto found = std::find_if(handles.begin(), handles.end(), [&](const auto& match) {
                    return match.Lock().Get() == edge.Get();
                });
                CHECK(found != handles.end());
                return static_cast<int>(found - handles.begin());
            };
            const auto compare = [&] {
                const auto before = Snapshot(graph);
                const auto actual = AnalyzeTimeouts(graph);
                std::vector<ConflictKey> observed;
                for (int i = 0; i < actual.GetSize(); ++i) {
                    const auto& conflict = actual.GetRef(i);
                    const auto handler = conflict.handler.Lock();
                    CHECK(handler);
                    const int vertex = std::stoi(handler->GetData().name);
                    CHECK(graph.GetNode(vertex).Lock().Get() == handler.Get());
                    observed.emplace_back(vertex, conflict.incoming ? indexOf(*conflict.incoming) : -1,
                                          indexOf(conflict.outgoing), conflict.allowedTime,
                                          conflict.outgoingBudget, conflict.excess);
                }
                std::sort(observed.begin(), observed.end());
                CHECK(observed == ReferenceConflicts(external, calls));
                CHECK(Snapshot(graph) == before);
            };
            compare();
            if (!calls.empty()) {
                calls.front().data = data();
                graph.SetEdgeData(handles.front(), calls.front().data);
                const int vertex = calls.front().from;
                external[vertex] = time();
                graph.SetNodeData(graph.GetNode(vertex), {std::to_string(vertex), external[vertex]});
                compare();
            }
        } catch (const std::exception& error) {
            throw std::runtime_error("seed " + std::to_string(seed) + ", sample " +
                                     std::to_string(sample) + ": " + error.what());
        }
    }
}

void LargeGeneratedGraph(bool array) {
    using Mode = TimeoutGenerationMode;
    TimeoutGenerationOptions options{400, array, 0.025, 42715, Mode::WithoutConflicts};
    const auto safe = GenerateTimeoutGraph(options);
    CHECK(safe->GetNodeCount() == 400 && safe->GetEdgeCount() > 400);
    CHECK(AnalyzeTimeouts(*safe).GetSize() == 0);
    options.mode = Mode::WithConflicts;
    const auto unsafe = GenerateTimeoutGraph(options);
    CHECK(unsafe->GetEdgeCount() == safe->GetEdgeCount());
    const auto before = Snapshot(*unsafe);
    const auto conflicts = AnalyzeTimeouts(*unsafe);
    CHECK(conflicts.GetSize() > 0);
    for (int i = 0; i < conflicts.GetSize(); ++i) {
        const auto& conflict = conflicts.GetRef(i);
        CHECK(conflict.handler.Lock() && conflict.outgoing.Lock());
        CHECK(conflict.allowedTime == 50 && conflict.outgoingBudget == 100 && conflict.excess == 50);
    }
    CHECK(Snapshot(*unsafe) == before);
}

} // namespace

int main(int argc, char** argv) {
    if (argc != 3) return 2;
    const bool array = std::string(argv[1]) == "array";
    const std::string scenario = argv[2];
    try {
        if (scenario == "example") {
            DesignExample(array);
        } else if (scenario == "conflict_free") {
            ConflictFree(array);
        } else if (scenario == "all_pairs") {
            AllPairs(array);
        } else if (scenario == "invalid") {
            InvalidGraphs(array);
        } else if (scenario == "large_values") {
            LargeValues(array);
        } else if (scenario == "generation") {
            Generation(array);
        } else if (scenario == "reference") {
            RandomAnalysis(array);
        } else if (scenario == "large_generated") {
            LargeGeneratedGraph(array);
        } else {
            return 2;
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
