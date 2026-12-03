#include "Benchmarks.h"

#include <charconv>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <type_traits>

namespace {

using namespace lab3_benchmarks;

std::string ShellQuote(const std::string& value) {
    std::string result = "'";
    for (char character : value) result += character == '\'' ? "'\\''" : std::string(1, character);
    return result + "'";
}

void RunProbe(const MemoryRequest& request, const std::function<bool(const MemorySample&)>& emit) {
    auto command = ShellQuote(LAB3_MEMORY_PROBE_PATH);
    for (const auto& arg : MemoryArguments(request)) command += " " + ShellQuote(arg);
    const auto closeProbe = [](FILE* stream) { pclose(stream); };
    std::unique_ptr<FILE, decltype(closeProbe)> process(popen(command.c_str(), "r"), closeProbe);
    if (!process) throw std::runtime_error("cannot start lab3_memory_probe");
    char line[256];
    bool cancelled = false;
    while (std::fgets(line, sizeof(line), process.get())) {
        std::istringstream sample(line);
        const auto point = ReadMemorySample(sample);
        sample >> std::ws;
        if (!sample.eof()) throw std::runtime_error("unexpected memory probe output");
        if (!emit(point)) {
            cancelled = true;
            break;
        }
    }
    const int status = pclose(process.release());
    if (!cancelled && status != 0) throw std::runtime_error("lab3_memory_probe failed");
}

template<typename T>
T Parse(const std::string& value) {
    if constexpr (std::is_same_v<T, double>) {
        std::size_t count;
        const double number = std::stod(value, &count);
        if (count == value.size()) return number;
    } else {
        T number{};
        const auto end = value.data() + value.size();
        const auto result = std::from_chars(value.data(), end, number);
        if (result.ec == std::errc{} && result.ptr == end) return number;
    }
    throw std::invalid_argument("invalid number: " + value);
}

class Options {
public:
    Options(int argc, char** argv, int first) {
        if ((argc - first) % 2 != 0) throw std::invalid_argument("each option requires a value");
        for (int i = first; i < argc; i += 2) {
            if (!values_.emplace(argv[i], argv[i + 1]).second) {
                throw std::invalid_argument("duplicate option: " + std::string(argv[i]));
            }
        }
    }

    std::string Take(const char* name) {
        const auto option = values_.extract(name);
        return option.empty() ? std::string{} : option.mapped();
    }

    template<typename T>
    void Read(const char* name, T& target) {
        const auto value = Take(name);
        if (!value.empty()) target = Parse<T>(value);
    }

    template<typename T>
    void Read(const char* name, std::vector<T>& target) {
        const auto value = Take(name);
        if (value.empty()) return;
        if (value.back() == ',') throw std::invalid_argument("empty list item");
        target.clear();
        std::istringstream parts(value);
        std::string item;
        while (std::getline(parts, item, ',')) target.push_back(Parse<T>(item));
    }

    void Read(Sampling& sampling) {
        Read("--repeats", sampling.repeats);
        Read("--warmups", sampling.warmups);
    }

    void Check() const {
        if (!values_.empty()) throw std::invalid_argument("unknown option: " + values_.begin()->first);
    }

private:
    std::map<std::string, std::string> values_;
};

void Usage(std::ostream& stream) {
    stream << "lab3_bench <storage|coloring|density|memory|timeouts> [quick|extended] [options]\n"
           << "  General: --output FILE; timed experiments: --repeats N --warmups N\n"
           << "  storage:  --sizes LIST --edges-per-vertex N --seed N\n"
           << "  coloring: --linear-size N --complete-size N --random-size N --densities LIST --seeds LIST\n"
           << "  density:  --size N --densities LIST --seed N\n"
           << "  memory:   --parallel-edges N --memory-vertices N --checkpoints N\n"
           << "  timeouts: --hub-sizes LIST --sizes LIST --densities LIST --seed N\n"
           << "  LIST uses comma-separated values. CSV goes to stdout by default.\n";
}

Report Run(std::string_view name, Preset preset, Options& options) {
    if (name == "storage") {
        auto settings = StorageDefaults(preset);
        options.Read("--sizes", settings.sizes);
        options.Read("--edges-per-vertex", settings.edgesPerVertex);
        options.Read("--seed", settings.seed);
        options.Read(settings.sampling);
        options.Check();
        return RunStorage(settings, RunProbe);
    }
    if (name == "coloring") {
        auto settings = ColoringDefaults(preset);
        options.Read("--linear-size", settings.linearSize);
        options.Read("--complete-size", settings.completeSize);
        options.Read("--random-size", settings.randomSize);
        options.Read("--densities", settings.probabilities);
        options.Read("--seeds", settings.seeds);
        options.Read(settings.sampling);
        options.Check();
        return RunColoring(settings);
    }
    if (name == "density") {
        auto settings = DensityDefaults(preset);
        options.Read("--size", settings.vertices);
        options.Read("--densities", settings.probabilities);
        options.Read("--seed", settings.seed);
        options.Read(settings.sampling);
        options.Check();
        return RunDensity(settings);
    }
    if (name == "memory") {
        auto settings = MemoryDefaults(preset);
        options.Read("--parallel-edges", settings.parallelEdges);
        options.Read("--memory-vertices", settings.vertices);
        options.Read("--checkpoints", settings.checkpoints);
        options.Check();
        return RunMemory(settings, RunProbe);
    }
    if (name == "timeouts") {
        auto settings = TimeoutDefaults(preset);
        options.Read("--hub-sizes", settings.hubSizes);
        options.Read("--sizes", settings.dagSizes);
        options.Read("--densities", settings.probabilities);
        options.Read("--seed", settings.seed);
        options.Read(settings.sampling);
        options.Check();
        return RunTimeouts(settings);
    }
    throw std::invalid_argument("unknown experiment: " + std::string(name));
}

} // namespace

int main(int argc, char** argv) {
    try {
        if (argc == 2 && std::string_view(argv[1]) == "--help") {
            Usage(std::cout);
            return 0;
        }
        if (argc < 2) {
            Usage(std::cerr);
            return 1;
        }
        int firstOption = 2;
        auto preset = Preset::Quick;
        if (argc > 2 && std::string_view(argv[2]).substr(0, 2) != "--") {
            const std::string_view mode = argv[firstOption++];
            if (mode == "extended") preset = Preset::Extended;
            else if (mode != "quick") throw std::invalid_argument("unknown preset");
        }
        Options options(argc, argv, firstOption);
        const auto output = options.Take("--output");
        const auto report = Run(argv[1], preset, options);
        if (output.empty()) {
            WriteCsv(std::cout, report);
        } else {
            std::ofstream file(output);
            if (!file) throw std::runtime_error("cannot open output file: " + output);
            WriteCsv(file, report);
            file.close();
            if (!file) throw std::runtime_error("cannot finish writing output file");
        }
    } catch (const std::exception& error) {
        std::cerr << "lab3_bench: " << error.what() << '\n';
        return 1;
    }
}
