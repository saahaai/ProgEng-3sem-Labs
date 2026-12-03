#ifndef LAB3_TIMEOUT_ANALYZER_H
#define LAB3_TIMEOUT_ANALYZER_H

#include "../algorithms/TopologicalSort.h"

#include <cstdint>
#include <limits>
#include <optional>
#include <string>

namespace timeout_analysis {

struct HandlerData {
    std::string name;
    std::optional<int> externalBudget;
};

struct CallData {
    int timeout;
    int retries;
    int delay;
};

using TimeoutGraph = Graph<HandlerData, CallData>;
using CallHandle = WeakPtr<const Edge<HandlerData, CallData>>;

struct TimeoutConflict {
    WeakPtr<const Node<HandlerData, CallData>> handler;
    // An empty optional denotes an external budget, even after the graph is destroyed.
    std::optional<CallHandle> incoming;
    CallHandle outgoing;
    std::int64_t allowedTime;
    std::int64_t outgoingBudget;
    std::int64_t excess;
};

inline DynamicArray<TimeoutConflict> AnalyzeTimeouts(const TimeoutGraph& graph) {
    if (!graph.IsDirected()) {
        throw InvalidArgumentException("AnalyzeTimeouts - требуется ориентированный граф");
    }
    graph_algorithms::TopologicalSort(graph);

    graph.ForEachNode([](const auto& handler) {
        const auto node = handler.Lock();
        const auto& external = node->GetData().externalBudget;
        if (external && *external <= 0) {
            throw InvalidArgumentException("AnalyzeTimeouts - внешний бюджет должен быть положительным");
        }
        if (!external && node->GetInDegree() == 0) {
            throw InvalidArgumentException("AnalyzeTimeouts - у начальной вершины нет внешнего бюджета");
        }
        node->ForEachOut([](const CallHandle& outgoing) {
            const auto edge = outgoing.Lock();
            const auto& call = edge->GetData();
            if (call.timeout <= 0 || call.retries < 0 || call.delay < 0) {
                throw InvalidArgumentException("AnalyzeTimeouts - некорректные параметры вызова");
            }
        });
    });

    // With M = INT_MAX, the largest budget (M + 1) * M + M * M fits in int64_t.
    static_assert(std::numeric_limits<int>::digits <= 31, "Timeout budget requires int of at most 32 bits");
    DynamicArray<TimeoutConflict> conflicts;
    graph.ForEachNode([&](const auto& handler) {
        const auto node = handler.Lock();
        const auto& external = node->GetData().externalBudget;
        node->ForEachOut([&](const CallHandle& outgoing) {
            const auto edge = outgoing.Lock();
            const auto& call = edge->GetData();
            const std::int64_t timeout = call.timeout;
            const std::int64_t retries = call.retries;
            const std::int64_t delay = call.delay;
            const std::int64_t budget = (retries + 1) * timeout + retries * delay;

            const auto compare = [&](std::int64_t allowed, const std::optional<CallHandle>& incoming) {
                if (budget > allowed) {
                    conflicts.push_back({handler, incoming, outgoing, allowed, budget, budget - allowed});
                }
            };
            node->ForEachIn([&](const CallHandle& incoming) {
                compare(incoming.Lock()->GetData().timeout, incoming);
            });
            if (external) {
                compare(*external, std::nullopt);
            }
        });
    });
    return conflicts;
}

} // namespace timeout_analysis

#endif
