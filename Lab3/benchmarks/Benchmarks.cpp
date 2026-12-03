#include "Benchmarks.h"
#include "Inputs.h"

#include "../core/algorithms/BFS.h"
#include "../core/algorithms/Coloring.h"
#include "../core/algorithms/DFS.h"
#include "../core/algorithms/Dijkstra.h"
#include "../core/algorithms/GraphGenerator.h"
#include "../core/algorithms/Prim.h"
#include "../core/application/TimeoutGraphGenerator.h"

#include <chrono>
#include <cmath>
#include <iomanip>
#include <istream>
#include <limits>
#include <locale>
#include <ostream>
#include <sstream>
#include <stdexcept>

namespace lab3_benchmarks {
namespace {

using namespace graph_algorithms;
using namespace timeout_analysis;
using namespace detail;
using Clock = std::chrono::steady_clock;

constexpr auto Weight = [](int value) { return value; };
constexpr auto Vertex = [](int index) { return index; };

void Require(bool condition, const char* message) {
    if (!condition) throw std::invalid_argument(message);
}

void Verify(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void ValidateSize(int size) {
    Require(size >= 2 && size <= 5000, "vertex count must be between 2 and 5000");
}

void ValidateSizes(const std::vector<int>& sizes) {
    Require(!sizes.empty(), "at least one size is required");
    for (int size : sizes) ValidateSize(size);
}

void ValidateProbabilities(const std::vector<double>& values) {
    Require(!values.empty(), "at least one probability is required");
    for (double value : values) Require(value >= 0 && value <= 1, "probability must be in [0, 1]");
}

Row GraphRow(const char* topology, bool array, int vertices, int edges) {
    Row row;
    row.topology = topology;
    row.storage = array ? "array" : "list";
    row.vertices = vertices;
    row.edges = edges;
    return row;
}

Row SimpleGraphRow(const char* topology, bool array, int vertices, int edges) {
    auto row = GraphRow(topology, array, vertices, edges);
    row.density = static_cast<double>(edges) / MaxEdges(vertices);
    return row;
}

struct Cancelled {};

class Runner {
public:
    Runner(Experiment experiment, const Control& control) : report{experiment, {}, false}, control_(control) {}

    void CheckCancel() const {
        if (control_.cancel && control_.cancel()) throw Cancelled{};
    }

    template<typename Prepare, typename Action, typename Observe>
    void Measure(Row row, Sampling settings, Prepare prepare, Action action, Observe observe) {
        std::vector<double> times;
        times.reserve(settings.repeats);
        const int total = settings.warmups + settings.repeats;
        for (int i = 0; i < total; ++i) {
            CheckCancel();
            auto input = prepare();
            CheckCancel();
            const auto start = Clock::now();
            const auto result = action(input);
            const auto stop = Clock::now();
            observe(row, result, input);
            if (i >= settings.warmups) {
                times.push_back(std::chrono::duration<double, std::nano>(stop - start).count());
            }
            // Destruction of the result and prepared graph is also outside the timer.
            Progress(row, i + 1, total);
        }
        row.time = Summarize(std::move(times), settings);
        report.rows.push_back(std::move(row));
    }

    template<typename Action, typename Observe>
    void Measure(Row row, Sampling sampling, Action action, Observe observe) {
        Measure(std::move(row), sampling, [] { return 0; },
                [&](int) { return action(); },
                [&](Row& sample, const auto& result, int) { observe(sample, result); });
    }

    void Memory(const MemoryRequest& request, const MemoryProbe& probe, Row row) {
        CheckCancel();
        const int total = request.scenario == MemoryRequest::Scenario::Sparse ? 1 : 2 * request.checkpoints + 1;
        int sample = 0;
        bool stopped = false;
        probe(request, [&](const MemorySample& point) {
            if (stopped || (control_.cancel && control_.cancel())) {
                stopped = true;
                return false;
            }
            Verify(sample < total && point.vertices >= 0 && point.edges >= 0 &&
                   point.liveBytes <= point.peakBytes, "invalid memory probe output");
            auto output = row;
            output.vertices = point.vertices;
            output.edges = point.edges;
            output.liveBytes = point.liveBytes;
            output.peakBytes = point.peakBytes;
            if (request.scenario == MemoryRequest::Scenario::Sparse) {
                Verify(point.vertices == row.vertices && point.edges == row.edges, "probe used different graph size");
            } else {
                output.checkpoint = sample;
                output.targetVertices = request.vertices;
                if (request.scenario == MemoryRequest::Scenario::Parallel) output.targetEdges = request.edges;
                output.checkpoints = request.checkpoints;
                output.operation = sample == 0 ? "initial" : sample <= request.checkpoints ? "add" : "remove";
            }
            report.rows.push_back(std::move(output));
            Progress(report.rows.back(), ++sample, total);
            return true;
        });
        if (stopped) throw Cancelled{};
        Verify(sample == total, "memory probe returned incomplete results");
    }

    Report report;

private:
    void Progress(const Row& row, int current, int total) const {
        if (control_.progress) control_.progress(row, current, total);
    }

    const Control& control_;
};

template<typename Action>
Report Run(Experiment experiment, const Control& control, Action action) {
    Runner runner(experiment, control);
    try {
        runner.CheckCancel();
        action(runner);
    } catch (const Cancelled&) {
        runner.report.cancelled = true;
    }
    return std::move(runner.report);
}

void ValidateSampling(Sampling sampling) {
    Require(sampling.repeats >= 1 && sampling.repeats <= 1000 &&
            sampling.warmups >= 0 && sampling.warmups <= 1000, "invalid sampling counts");
}

void MeasureBfs(Runner& runner, Row row, Sampling sampling, const IntGraph& graph, const NodeHandle& start) {
    row.operation = "bfs";
    runner.Measure(row, sampling, [&] { return BFS(graph, start); }, [&](Row& output, const auto& order) {
        Verify(order.GetLength() > 0 && order.Get(0).Lock().Get() == start.Lock().Get(), "invalid BFS result");
        output.reachable = order.GetLength();
    });
}

void MeasureDijkstra(Runner& runner, Row row, Sampling sampling, const IntGraph& graph, const NodeHandle& start) {
    row.operation = "dijkstra";
    runner.Measure(row, sampling, [&] { return Dijkstra(graph, start, Weight); }, [&](Row& output, const auto& result) {
        Verify(result.distances.GetSize() == row.vertices && result.distances.Get(0) == 0, "invalid Dijkstra result");
        int reachable = 0;
        for (int i = 0; i < row.vertices; ++i) reachable += result.distances.GetRef(i).has_value();
        output.reachable = reachable;
    });
}

void MeasureColorings(Runner& runner, Row row, Sampling sampling, const IntGraph& graph) {
    const auto observe = [&](Row& output, const auto& result) {
        Verify(result.colors.GetSize() == row.vertices && result.colorCount > 0, "invalid coloring");
        output.colors = result.colorCount;
    };
    row.operation = "greedy_coloring";
    runner.Measure(row, sampling, [&] { return GreedyColoring(graph); }, observe);
    row.operation = "welsh_powell";
    runner.Measure(row, sampling, [&] { return WelshPowell(graph); }, observe);
}

std::uint64_t CountPairs(const TimeoutGraph& graph) {
    std::uint64_t total = 0;
    graph.ForEachNode([&](const auto& handle) {
        const auto node = handle.Lock();
        const auto incoming = static_cast<std::uint64_t>(node->GetInDegree()) +
                              node->GetData().externalBudget.has_value();
        const auto pairs = incoming * node->GetOutDegree();
        if (pairs > std::numeric_limits<std::uint64_t>::max() - total) {
            throw std::overflow_error("checked pair count overflow");
        }
        total += pairs;
    });
    return total;
}

void MeasureTimeout(Runner& runner, Row row, Sampling sampling, const TimeoutGraph& graph,
                    std::optional<std::uint64_t> expected = std::nullopt) {
    row.pairs = CountPairs(graph);
    // Every checked pair can yield a conflict. Bound worst-case result allocation.
    Require(*row.pairs <= 500000, "timeout configuration exceeds 500000 checked pairs");
    runner.Measure(row, sampling, [&] { return AnalyzeTimeouts(graph); },
                   [&](Row& output, const auto& result) {
        const auto count = static_cast<std::uint64_t>(result.GetSize());
        Verify(count <= *row.pairs && (!expected || count == *expected), "unexpected timeout conflict count");
        output.conflicts = count;
    });
}

UnqPtr<TimeoutGraph> TimeoutShape(int m, bool hub, int conflictingOutputs) {
    auto graph = MakeUnq<TimeoutGraph>(true, true);
    const int size = 2 * m + 1;
    std::vector<WeakPtr<const Node<HandlerData, CallData>>> nodes;
    for (int i = 0; i < size; ++i) {
        const bool root = hub ? i < m : i == 0;
        nodes.push_back(graph->AddNode({std::to_string(i), root ? std::optional<int>(50) : std::nullopt}));
    }
    for (int i = 0; i < 2 * m; ++i) {
        const int from = hub && i >= m ? m : i;
        const int to = hub && i < m ? m : i + 1;
        const int retries = hub && i >= m && i - m < conflictingOutputs ? 1 : 0;
        graph->AddEdge(nodes[from], nodes[to], {50, retries, 0});
    }
    return graph;
}

} // namespace

StorageSettings StorageDefaults(Preset preset) {
    StorageSettings settings;
    settings.sizes = preset == Preset::Quick ? std::vector<int>{100, 500} : std::vector<int>{100, 500, 1000, 2000};
    return settings;
}

ColoringSettings ColoringDefaults(Preset preset) {
    if (preset == Preset::Quick) return {150, 45, 100, {0.02, 0.10, 0.35}, {41, 503, 8123}, {}};
    return {400, 100, 220, {0.02, 0.10, 0.35}, {41, 503, 8123, 18013, 25943}, {}};
}

DensitySettings DensityDefaults(Preset preset) {
    return {preset == Preset::Quick ? 120 : 240, {0.01, 0.05, 0.10, 0.25, 0.50, 1.00}, 92831, {}};
}

MemorySettings MemoryDefaults(Preset preset) {
    return preset == Preset::Quick ? MemorySettings{1024, 200, 4} : MemorySettings{8192, 800, 8};
}

TimeoutSettings TimeoutDefaults(Preset preset) {
    if (preset == Preset::Quick) return {{40, 100}, {100, 250}, {0.01, 0.04}, 92831, {}};
    return {{50, 150, 300}, {100, 300, 600}, {0.01, 0.04}, 92831, {}};
}

Report RunStorage(const StorageSettings& settings, const MemoryProbe& probe, const Control& control) {
    ValidateSampling(settings.sampling);
    ValidateSizes(settings.sizes);
    Require(settings.edgesPerVertex >= 1 && settings.edgesPerVertex <= 20, "edges per vertex must be in [1, 20]");
    Require(static_cast<bool>(probe), "storage experiment requires the external memory probe");
    return Run(Experiment::Storage, control, [&](Runner& runner) {
        for (int size : settings.sizes) {
            runner.CheckCancel();
            const int count = std::min(size * settings.edgesPerVertex, MaxEdges(size));
            const auto input = SparseInput(size, count, settings.seed);
            for (bool array : {true, false}) {
                runner.CheckCancel();
                auto row = SimpleGraphRow("sparse_connected", array, size, count);
                row.seed = settings.seed;
                row.operation = "build";
                const auto build = [&] { return Build(size, input, array); };
                runner.Measure(row, settings.sampling, build, [&](Row&, const auto& graph) {
                    Verify(graph->GetNodeCount() == size && graph->GetEdgeCount() == count, "invalid built graph");
                });

                row.operation = "remove_edges";
                row.removed = (count + 9) / 10;
                runner.Measure(row, settings.sampling, [&] {
                    auto graph = build();
                    std::vector<EdgeHandle> edges;
                    int index = 0;
                    graph->ForEachEdge([&](const auto& handle) { if (index++ % 10 == 0) edges.push_back(handle); });
                    return std::make_pair(std::move(graph), std::move(edges));
                }, [](auto& work) {
                    for (const auto& edge : work.second) work.first->RemoveEdge(edge);
                    return work.second.size();
                }, [&](Row&, std::size_t removed, const auto& work) {
                    Verify(removed == static_cast<std::size_t>(*row.removed) &&
                           work.first->GetEdgeCount() == count - *row.removed, "edge deletion count mismatch");
                });

                row.operation = "remove_vertices";
                row.removed = (size + 9) / 10;
                const int remainingEdges = static_cast<int>(std::count_if(input.begin(), input.end(), [](const Arc& arc) {
                    return arc.from % 10 != 0 && arc.to % 10 != 0;
                }));
                runner.Measure(row, settings.sampling, [&] {
                    auto graph = build();
                    std::vector<NodeHandle> nodes;
                    graph->ForEachNode([&](const auto& node) {
                        if (node.Lock()->GetData() % 10 == 0) nodes.push_back(node);
                    });
                    return std::make_pair(std::move(graph), std::move(nodes));
                }, [](auto& work) {
                    for (const auto& node : work.second) work.first->RemoveNode(node);
                    return work.second.size();
                }, [&](Row&, std::size_t removed, const auto& work) {
                    Verify(removed == static_cast<std::size_t>(*row.removed) &&
                           work.first->GetNodeCount() == size - *row.removed &&
                           work.first->GetEdgeCount() == remainingEdges, "vertex deletion count mismatch");
                });
                row.removed.reset();

                runner.CheckCancel();
                const auto graph = build();
                const auto start = graph->GetNode(0);
                MeasureBfs(runner, row, settings.sampling, *graph, start);
                MeasureDijkstra(runner, row, settings.sampling, *graph, start);
                row.operation = "memory";
                runner.Memory({MemoryRequest::Scenario::Sparse, array, size, count, 0, settings.seed}, probe, row);
            }
        }
    });
}

Report RunColoring(const ColoringSettings& settings, const Control& control) {
    ValidateSampling(settings.sampling);
    for (int size : {settings.linearSize, settings.completeSize, settings.randomSize}) ValidateSize(size);
    Require(settings.completeSize <= 600 && settings.randomSize <= 600,
            "coloring complete/random vertex count must be at most 600");
    ValidateProbabilities(settings.probabilities);
    Require(!settings.seeds.empty(), "at least one coloring seed is required");
    return Run(Experiment::Coloring, control, [&](Runner& runner) {
        const auto study = [&](const char* name, GraphTopology topology, int size,
                               std::optional<double> probability, std::optional<std::uint32_t> seed) {
            runner.CheckCancel();
            const auto graph = GenerateGraph({topology, size, false, true, probability.value_or(0), seed.value_or(0)},
                                             Vertex, [](int, int) { return 1; });
            auto row = SimpleGraphRow(name, true, size, graph->GetEdgeCount());
            row.seed = seed;
            row.probability = probability;
            MeasureColorings(runner, row, settings.sampling, *graph);
        };
        study("chain", GraphTopology::Chain, settings.linearSize, {}, {});
        study("tree", GraphTopology::Tree, settings.linearSize, {}, settings.seeds.front());
        study("complete", GraphTopology::Complete, settings.completeSize, {}, {});
        for (double p : settings.probabilities) {
            for (auto seed : settings.seeds) study("random", GraphTopology::Random, settings.randomSize, p, seed);
        }
        runner.CheckCancel();
        const auto first = Build(4, {{0, 2, 1}, {2, 3, 1}, {3, 1, 1}}, true);
        MeasureColorings(runner, SimpleGraphRow("ordered_path_4", true, 4, 3), settings.sampling, *first);
        runner.CheckCancel();
        const auto second = Build(6, {{0, 1, 1}, {0, 2, 1}, {2, 5, 1}, {3, 4, 1}, {4, 5, 1}}, true);
        MeasureColorings(runner, SimpleGraphRow("ordered_path_6", true, 6, 5), settings.sampling, *second);
    });
}

Report RunDensity(const DensitySettings& settings, const Control& control) {
    ValidateSampling(settings.sampling);
    ValidateSize(settings.vertices);
    Require(settings.vertices <= 600, "density experiment vertex count must be at most 600");
    ValidateProbabilities(settings.probabilities);
    return Run(Experiment::Density, control, [&](Runner& runner) {
        for (double p : settings.probabilities) {
            runner.CheckCancel();
            std::mt19937 random(settings.seed);
            const auto graph = GenerateGraph({GraphTopology::Random, settings.vertices, false, true, p, settings.seed},
                                             Vertex, [&](int, int) { return 1 + static_cast<int>(random() % 99); });
            const auto start = graph->GetNode(0);
            auto row = SimpleGraphRow("random", true, settings.vertices, graph->GetEdgeCount());
            row.seed = settings.seed;
            row.probability = p;
            MeasureBfs(runner, row, settings.sampling, *graph, start);
            row.operation = "dfs";
            runner.Measure(row, settings.sampling, [&] { return DFS(*graph, start); }, [&](Row& output, const auto& order) {
                Verify(order.GetLength() > 0 && order.Get(0).Lock().Get() == start.Lock().Get(), "invalid DFS result");
                output.reachable = order.GetLength();
            });
            MeasureDijkstra(runner, row, settings.sampling, *graph, start);
            row.operation = "prim";
            runner.Measure(row, settings.sampling, [&] { return Prim(*graph, Weight); }, [&](Row&, const auto& forest) {
                Verify(forest.edges.GetSize() < row.vertices &&
                       forest.totalWeight >= forest.edges.GetSize(), "invalid spanning forest");
            });
            MeasureColorings(runner, row, settings.sampling, *graph);
        }
    });
}

Report RunMemory(const MemorySettings& settings, const MemoryProbe& probe, const Control& control) {
    ValidateSize(settings.vertices);
    Require(settings.parallelEdges >= 1 && settings.parallelEdges <= 50000, "parallel edges must be in [1, 50000]");
    Require(settings.checkpoints >= 1 && settings.checkpoints <= std::min({100, settings.vertices, settings.parallelEdges}),
            "invalid memory checkpoint count");
    Require(static_cast<bool>(probe), "memory experiment requires the external memory probe");
    return Run(Experiment::Memory, control, [&](Runner& runner) {
        for (bool array : {true, false}) {
            runner.Memory({MemoryRequest::Scenario::Parallel, array, 2, settings.parallelEdges, settings.checkpoints, 0},
                          probe, GraphRow("parallel_edges", array, 0, 0));
            runner.Memory({MemoryRequest::Scenario::Mixed, array, settings.vertices, 0, settings.checkpoints, 0},
                          probe, GraphRow("chain_with_local_links", array, 0, 0));
        }
    });
}

Report RunTimeouts(const TimeoutSettings& settings, const Control& control) {
    ValidateSampling(settings.sampling);
    ValidateSizes(settings.hubSizes);
    ValidateSizes(settings.dagSizes);
    ValidateProbabilities(settings.probabilities);
    for (int m : settings.hubSizes) Require(m <= 500, "hub parameter must be at most 500");
    for (int size : settings.dagSizes) Require(size <= 1000, "timeout DAG must have at most 1000 vertices");
    return Run(Experiment::Timeouts, control, [&](Runner& runner) {
        for (int m : settings.hubSizes) {
            runner.CheckCancel();
            const auto chain = TimeoutShape(m, false, 0);
            auto row = SimpleGraphRow("timeout_chain", true, 2 * m + 1, 2 * m);
            row.operation = "structure_no_conflicts";
            MeasureTimeout(runner, row, settings.sampling, *chain, 0);
            runner.CheckCancel();
            const auto hub = TimeoutShape(m, true, 0);
            row.topology = "timeout_hub";
            MeasureTimeout(runner, row, settings.sampling, *hub, 0);
            const int few = std::max(1, m / 20);
            row.operation = "conflicts_few";
            runner.CheckCancel();
            const auto fewGraph = TimeoutShape(m, true, few);
            MeasureTimeout(runner, row, settings.sampling, *fewGraph, static_cast<std::uint64_t>(m) * few);
            row.operation = "conflicts_many";
            runner.CheckCancel();
            const auto manyGraph = TimeoutShape(m, true, m);
            MeasureTimeout(runner, row, settings.sampling, *manyGraph, static_cast<std::uint64_t>(m) * m);
        }
        for (int size : settings.dagSizes) {
            for (double p : settings.probabilities) {
                runner.CheckCancel();
                const auto graph = GenerateTimeoutGraph({size, true, p, settings.seed, TimeoutGenerationMode::Random});
                auto row = SimpleGraphRow("random_dag", true, size, graph->GetEdgeCount());
                row.operation = "scaling";
                row.seed = settings.seed;
                row.probability = p;
                MeasureTimeout(runner, row, settings.sampling, *graph);
            }
        }
    });
}

std::vector<std::string> MemoryArguments(const MemoryRequest& request) {
    const char* scenario = request.scenario == MemoryRequest::Scenario::Sparse ? "sparse" :
                           request.scenario == MemoryRequest::Scenario::Parallel ? "parallel" : "mixed";
    return {scenario, request.array ? "array" : "list", std::to_string(request.vertices),
            std::to_string(request.edges), std::to_string(request.checkpoints), std::to_string(request.seed)};
}

MemorySample ReadMemorySample(std::istream& stream) {
    MemorySample sample{};
    if (!(stream >> sample.vertices >> sample.edges >> sample.liveBytes >> sample.peakBytes)) {
        throw std::runtime_error("cannot read memory probe sample");
    }
    return sample;
}

void WriteCsv(std::ostream& stream, const Report& report) {
    const auto writeLine = [&](const std::vector<std::string>& fields) {
        for (std::size_t i = 0; i < fields.size(); ++i) {
            if (i) stream << ',';
            const auto& field = fields[i];
            if (field.find_first_of(",\"\r\n") == std::string::npos) {
                stream << field;
            } else {
                stream << '"';
                for (char c : field) {
                    if (c == '"') stream << '"';
                    stream << c;
                }
                stream << '"';
            }
        }
        stream << '\n';
    };
    const auto field = [](const auto& value) {
        if (!value) return std::string{};
        std::ostringstream item;
        item.imbue(std::locale::classic());
        item << std::setprecision(std::numeric_limits<double>::max_digits10) << *value;
        return item.str();
    };
    const auto kind = report.experiment;
    std::vector<std::string> header{"topology", "storage", "operation", "vertices", "edges"};
    const auto append = [](auto& fields, std::initializer_list<std::string> extra) {
        fields.insert(fields.end(), extra);
    };
    if (kind != Experiment::Memory) {
        header.push_back("seed");
        if (kind != Experiment::Storage) header.push_back("edge_probability");
        append(header, {"actual_density", "median_ns", "min_ns", "max_ns", "repeats", "warmups"});
    }
    if (kind == Experiment::Storage) append(header, {"removed", "reachable"});
    if (kind == Experiment::Density) append(header, {"reachable"});
    if (kind == Experiment::Storage || kind == Experiment::Memory) append(header, {"live_bytes", "peak_bytes"});
    if (kind == Experiment::Memory) append(header, {"checkpoint", "target_vertices", "target_parallel_edges", "checkpoints_per_phase"});
    if (kind == Experiment::Coloring || kind == Experiment::Density) append(header, {"colors"});
    if (kind == Experiment::Timeouts) append(header, {"pairs", "conflicts"});
    writeLine(header);
    for (const auto& row : report.rows) {
        std::vector<std::string> fields{row.topology, row.storage, row.operation,
                                       std::to_string(row.vertices), std::to_string(row.edges)};
        if (kind != Experiment::Memory) {
            fields.push_back(field(row.seed));
            if (kind != Experiment::Storage) fields.push_back(field(row.probability));
            fields.push_back(field(row.density));
            if (row.time) {
                append(fields, {field(std::optional(row.time->medianNs)), field(std::optional(row.time->minNs)),
                                field(std::optional(row.time->maxNs)), std::to_string(row.time->repeats),
                                std::to_string(row.time->warmups)});
            } else {
                append(fields, {"", "", "", "", ""});
            }
        }
        if (kind == Experiment::Storage) append(fields, {field(row.removed), field(row.reachable)});
        if (kind == Experiment::Density) append(fields, {field(row.reachable)});
        if (kind == Experiment::Storage || kind == Experiment::Memory) append(fields, {field(row.liveBytes), field(row.peakBytes)});
        if (kind == Experiment::Memory) append(fields, {field(row.checkpoint), field(row.targetVertices), field(row.targetEdges),
                                                      field(row.checkpoints)});
        if (kind == Experiment::Coloring || kind == Experiment::Density) append(fields, {field(row.colors)});
        if (kind == Experiment::Timeouts) append(fields, {field(row.pairs), field(row.conflicts)});
        writeLine(fields);
    }
    if (!stream) throw std::runtime_error("could not write benchmark CSV");
}

} // namespace lab3_benchmarks
