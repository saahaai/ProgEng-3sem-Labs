#include "Benchmarks.h"
#include "Inputs.h"

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <tuple>

namespace {

using namespace lab3_benchmarks;
using namespace lab3_benchmarks::detail;

void Check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void CheckInputs() {
    const auto input = SparseInput(20, 60, 15);
    const auto array = Build(20, input, true);
    const auto list = Build(20, SparseInput(20, 60, 15), false);
    const auto snapshot = [](const IntGraph& graph) {
        std::vector<std::tuple<int, int, int>> edges;
        graph.ForEachEdge([&](const auto& h) {
            const auto edge = h.Lock();
            edges.emplace_back(edge->GetFrom().Lock()->GetData(), edge->GetTo().Lock()->GetData(), edge->GetData());
        });
        return edges;
    };
    Check(array->GetNodeCount() == 20 && array->GetEdgeCount() == 60, "unexpected sparse input size");
    const auto edges = snapshot(*array);
    Check(edges == snapshot(*list), "representations received different weights or edges");
    std::set<std::pair<int, int>> pairs;
    for (const auto& [from, to, weight] : edges) {
        Check(from < to && weight > 0 && pairs.emplace(from, to).second, "invalid sparse edge");
    }
}

void CheckTimings() {
    const auto odd = Summarize({30, 10, 20}, {3, 2});
    Check(odd.minNs == 10 && odd.medianNs == 20 && odd.maxNs == 30, "incorrect odd median");
    const auto even = Summarize({40, 10, 30, 20}, {4, 0});
    Check(even.minNs == 10 && even.medianNs == 25 && even.maxNs == 40, "incorrect even median");

    int observations = 0;
    const auto cancelled = RunDensity({10, {0.5}, 4, {5, 0}}, {
        [&] { return observations >= 2; },
        [&](const Row&, int, int) { ++observations; },
    });
    Check(cancelled.cancelled && cancelled.rows.empty() && observations == 2, "incorrect cancellation");
}

void CheckTimeouts() {
    const auto result = RunTimeouts({{4}, {5}, {0}, 44, {1, 0}});
    Check(result.rows.size() == 5, "incorrect timeout rows");
    const std::uint64_t pairs[] = {8, 20, 20, 20, 0};
    const std::uint64_t conflicts[] = {0, 0, 4, 16, 0};
    for (std::size_t i = 0; i < result.rows.size(); ++i) {
        Check(result.rows[i].pairs == pairs[i] && result.rows[i].conflicts == conflicts[i],
              "incorrect checked pair or conflict count");
    }
}

void CheckCsv() {
    Row row;
    row.topology = "test, \"quoted\"";
    row.probability = 0.25;
    std::ostringstream output;
    WriteCsv(output, {Experiment::Density, {row}, false});
    const auto csv = output.str();
    Check(csv.find("median_ns,min_ns,max_ns") != std::string::npos, "missing timing columns");
    Check(csv.find("\"test, \"\"quoted\"\"\"") != std::string::npos, "incorrect CSV quoting");
    Check(csv.find(",0.25,") != std::string::npos, "incorrect numeric formatting");
    Check(csv.find("conflicts") == std::string::npos, "unrelated CSV column");
}

} // namespace

int main() {
    try {
        CheckInputs();
        CheckTimings();
        CheckTimeouts();
        CheckCsv();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
