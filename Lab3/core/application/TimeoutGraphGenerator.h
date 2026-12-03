#ifndef LAB3_TIMEOUT_GRAPH_GENERATOR_H
#define LAB3_TIMEOUT_GRAPH_GENERATOR_H

#include "TimeoutAnalyzer.h"
#include "../algorithms/GraphGenerator.h"

#include <cstdint>
#include <random>
#include <string>

namespace timeout_analysis {

enum class TimeoutGenerationMode { Random, WithoutConflicts, WithConflicts };

struct TimeoutGenerationOptions {
    int nodeCount = 0;
    bool useArray = true;
    double density = 0.5;
    std::uint32_t seed = 0;
    TimeoutGenerationMode mode = TimeoutGenerationMode::Random;
};

inline UnqPtr<TimeoutGraph> GenerateTimeoutGraph(const TimeoutGenerationOptions& options) {
    using Mode = TimeoutGenerationMode;
    const auto mode = options.mode;
    if (mode != Mode::Random && mode != Mode::WithoutConflicts && mode != Mode::WithConflicts) {
        throw InvalidArgumentException("GenerateTimeoutGraph - неизвестный режим генерации");
    }
    if (mode == Mode::WithConflicts && options.nodeCount < 2) {
        throw InvalidArgumentException("GenerateTimeoutGraph - для конфликта нужно хотя бы две вершины");
    }

    constexpr int fixedTimeout = 50;
    const CallData conflictingCall{fixedTimeout, 1, 0};
    std::mt19937 engine(options.seed);
    std::uniform_int_distribution<int> time(10, 100);
    std::uniform_int_distribution<int> retries(0, 2);
    std::uniform_int_distribution<int> delay(0, 20);
    bool conflictCreated = false;

    auto graph = graph_algorithms::GenerateGraph(
        {graph_algorithms::GraphTopology::RandomDag, options.nodeCount, true,
         options.useArray, options.density, options.seed},
        [&](int index) {
            const int budget = mode == Mode::Random ? time(engine) : fixedTimeout;
            return HandlerData{"Handler " + std::to_string(index), budget};
        },
        [&](int, int) {
            if (mode == Mode::Random) {
                return CallData{time(engine), retries(engine), delay(engine)};
            }
            if (mode == Mode::WithConflicts && !conflictCreated) {
                conflictCreated = true;
                return conflictingCall;
            }
            return CallData{fixedTimeout, 0, 0};
        });

    // Density is an edge probability. Conflict mode adds 0 -> 1 if the DAG is edgeless.
    if (mode == Mode::WithConflicts && !conflictCreated) {
        graph->AddEdge(graph->GetNode(0), graph->GetNode(1), conflictingCall);
    }
    return graph;
}

} // namespace timeout_analysis

#endif
