#pragma once

#include <cstdint>
#include <functional>
#include <iosfwd>
#include <optional>
#include <string>
#include <vector>

namespace lab3_benchmarks {

enum class Experiment { Storage, Coloring, Density, Memory, Timeouts };
enum class Preset { Quick, Extended };

struct Sampling {
    int repeats = 15;
    int warmups = 3;
};

struct Timing {
    double medianNs;
    double minNs;
    double maxNs;
    int repeats;
    int warmups;
};

struct Row {
    std::string topology;
    std::string storage;
    std::string operation;
    int vertices = 0;
    int edges = 0;
    std::optional<std::uint32_t> seed;
    std::optional<double> probability;
    std::optional<double> density;
    std::optional<Timing> time;
    std::optional<int> removed;
    std::optional<int> reachable;
    std::optional<int> colors;
    std::optional<std::uint64_t> pairs;
    std::optional<std::uint64_t> conflicts;
    std::optional<std::uint64_t> liveBytes;
    std::optional<std::uint64_t> peakBytes;
    std::optional<int> checkpoint;
    std::optional<int> targetVertices;
    std::optional<int> targetEdges;
    std::optional<int> checkpoints;
};

struct Report {
    Experiment experiment;
    std::vector<Row> rows;
    bool cancelled = false;
};

struct Control {
    std::function<bool()> cancel;
    // Runs on the calling thread. For memory, sample/total refer to checkpoints.
    std::function<void(const Row&, int sample, int total)> progress;
};

struct StorageSettings {
    std::vector<int> sizes;
    int edgesPerVertex = 3;
    std::uint32_t seed = 92831;
    Sampling sampling;
};

struct ColoringSettings {
    int linearSize;
    int completeSize;
    int randomSize;
    std::vector<double> probabilities;
    std::vector<std::uint32_t> seeds;
    Sampling sampling;
};

struct DensitySettings {
    int vertices;
    std::vector<double> probabilities;
    std::uint32_t seed = 92831;
    Sampling sampling;
};

struct MemorySettings {
    int parallelEdges;
    int vertices;
    int checkpoints = 4;
};

// Describes one graph in the external allocation-measurement process.
struct MemoryRequest {
    enum class Scenario { Sparse, Parallel, Mixed };
    Scenario scenario;
    bool array;
    int vertices;
    int edges;
    int checkpoints;
    std::uint32_t seed;
};

struct MemorySample {
    int vertices;
    int edges;
    std::uint64_t liveBytes;
    std::uint64_t peakBytes;
};

// Execute the probe in a separate process. Stop forwarding samples when emit
// returns false and finish or terminate the child before returning.
using MemoryProbe = std::function<void(const MemoryRequest&,
                                       const std::function<bool(const MemorySample&)>& emit)>;

struct TimeoutSettings {
    std::vector<int> hubSizes;
    std::vector<int> dagSizes;
    std::vector<double> probabilities;
    std::uint32_t seed = 92831;
    Sampling sampling;
};

StorageSettings StorageDefaults(Preset preset);
ColoringSettings ColoringDefaults(Preset preset);
DensitySettings DensityDefaults(Preset preset);
MemorySettings MemoryDefaults(Preset preset);
TimeoutSettings TimeoutDefaults(Preset preset);

Report RunStorage(const StorageSettings&, const MemoryProbe&, const Control& = {});
Report RunColoring(const ColoringSettings&, const Control& = {});
Report RunDensity(const DensitySettings&, const Control& = {});
Report RunMemory(const MemorySettings&, const MemoryProbe&, const Control& = {});
Report RunTimeouts(const TimeoutSettings&, const Control& = {});

std::vector<std::string> MemoryArguments(const MemoryRequest&);
MemorySample ReadMemorySample(std::istream&);
void WriteCsv(std::ostream&, const Report&);

} // namespace lab3_benchmarks
