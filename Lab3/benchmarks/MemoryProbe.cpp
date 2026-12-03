#include "Benchmarks.h"
#include "Inputs.h"

#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <new>
#include <stdexcept>
#include <string>

namespace {

using namespace lab3_benchmarks;
using namespace lab3_benchmarks::detail;

struct Allocation {
    void* base;
    std::size_t bytes;
    bool tracked;
};

bool tracking = false;
std::uint64_t live = 0;
std::uint64_t peak = 0;

class Track {
public:
    Track() { tracking = true; }
    ~Track() { tracking = false; }
};

void* Allocate(std::size_t bytes, std::size_t alignment = alignof(std::max_align_t)) {
    alignment = std::max(alignment, alignof(Allocation));
    const std::size_t overhead = sizeof(Allocation) + alignment - 1;
    std::size_t space = std::max<std::size_t>(1, bytes);
    if (space > std::numeric_limits<std::size_t>::max() - overhead) throw std::bad_alloc();
    space += overhead;
    auto* base = static_cast<char*>(std::malloc(space));
    if (!base) throw std::bad_alloc();
    void* address = base + sizeof(Allocation);
    space -= sizeof(Allocation);
    std::align(alignment, std::max<std::size_t>(1, bytes), address, space);
    ::new (static_cast<char*>(address) - sizeof(Allocation)) Allocation{base, bytes, tracking};
    if (tracking) {
        live += bytes;
        peak = std::max(peak, live);
    }
    return address;
}

void Free(void* address) noexcept {
    if (!address) return;
    const auto* allocation = reinterpret_cast<Allocation*>(static_cast<char*>(address) - sizeof(Allocation));
    if (allocation->tracked) live -= allocation->bytes;
    std::free(allocation->base);
}

void Emit(const IntGraph& graph) {
    std::cout << graph.GetNodeCount() << ' ' << graph.GetEdgeCount() << ' '
              << live << ' ' << peak << std::endl;
    if (!std::cout) throw std::runtime_error("cannot write memory sample");
}

UnqPtr<IntGraph> Create(bool array) {
    Track tracked;
    return MakeUnq<IntGraph>(false, array);
}

void Sparse(const MemoryRequest& request) {
    const auto input = SparseInput(request.vertices, request.edges, request.seed);
    std::vector<NodeHandle> nodes;
    nodes.reserve(request.vertices);
    auto graph = Create(request.array);
    {
        Track tracked;
        for (int i = 0; i < request.vertices; ++i) nodes.push_back(graph->AddNode(i));
        for (const auto& arc : input) graph->AddEdge(nodes[arc.from], nodes[arc.to], arc.weight);
    }
    Emit(*graph);
}

void Parallel(const MemoryRequest& request) {
    auto graph = Create(request.array);
    {
        Track tracked;
        graph->AddNode(0);
        graph->AddNode(1);
    }
    const auto from = graph->GetNode(0);
    const auto to = graph->GetNode(1);
    Emit(*graph);
    int count = 0;
    for (int i = 1; i <= 2 * request.checkpoints; ++i) {
        const int phase = i <= request.checkpoints ? i : 2 * request.checkpoints - i;
        const int target = request.edges * phase / request.checkpoints;
        {
            Track tracked;
            while (count < target) {
                graph->AddEdge(from, to, 1);
                ++count;
            }
            while (count > target) {
                graph->RemoveEdge(from.Lock()->GetOut(0));
                --count;
            }
        }
        Emit(*graph);
    }
}

void Mixed(const MemoryRequest& request) {
    auto graph = Create(request.array);
    Emit(*graph);
    int count = 0;
    for (int i = 1; i <= request.checkpoints; ++i) {
        const int target = request.vertices * i / request.checkpoints;
        {
            Track tracked;
            while (count < target) {
                const auto node = graph->AddNode(count);
                if (count > 0) graph->AddEdge(graph->GetNode(count - 1), node, 1);
                if (count > 2) graph->AddEdge(graph->GetNode(count - 3), node, 1);
                ++count;
            }
        }
        Emit(*graph);
    }
    for (int i = request.checkpoints - 1; i >= 0; --i) {
        const int target = request.vertices * i / request.checkpoints;
        {
            Track tracked;
            while (count > target) {
                const auto node = graph->GetNode(--count);
                // Remove a local link explicitly, then delete the vertex and its remaining edges.
                if (node.Lock()->GetInDegree() > 1) graph->RemoveEdge(node.Lock()->GetIn(1));
                graph->RemoveNode(node);
            }
        }
        Emit(*graph);
    }
}

void SelfTest() {
    auto* outside = ::operator new(31);
    void* first;
    void* second;
    {
        Track tracked;
        first = ::operator new(17);
        second = ::operator new[](23, std::align_val_t(64));
    }
    const bool full = live == 40 && peak == 40 && reinterpret_cast<std::uintptr_t>(second) % 64 == 0;
    ::operator delete(outside);
    ::operator delete(first);
    const bool partial = live == 23 && peak == 40;
    ::operator delete[](second, std::align_val_t(64));
    if (!full || !partial || live != 0 || peak != 40) throw std::runtime_error("allocation counter self-test failed");
}

} // namespace

void* operator new(std::size_t bytes) { return Allocate(bytes); }
void* operator new[](std::size_t bytes) { return Allocate(bytes); }
void* operator new(std::size_t bytes, std::align_val_t a) { return Allocate(bytes, static_cast<std::size_t>(a)); }
void* operator new[](std::size_t bytes, std::align_val_t a) { return Allocate(bytes, static_cast<std::size_t>(a)); }
void operator delete(void* p) noexcept { Free(p); }
void operator delete[](void* p) noexcept { Free(p); }
void operator delete(void* p, std::size_t) noexcept { Free(p); }
void operator delete[](void* p, std::size_t) noexcept { Free(p); }
void operator delete(void* p, std::align_val_t) noexcept { Free(p); }
void operator delete[](void* p, std::align_val_t) noexcept { Free(p); }
void operator delete(void* p, std::size_t, std::align_val_t) noexcept { Free(p); }
void operator delete[](void* p, std::size_t, std::align_val_t) noexcept { Free(p); }

int main(int argc, char** argv) {
    try {
        if (argc == 2 && std::string(argv[1]) == "--self-test") {
            SelfTest();
            return 0;
        }
        if (argc != 7) throw std::invalid_argument("expected scenario storage vertices edges checkpoints seed");
        const std::string scenario = argv[1], storage = argv[2];
        const auto number = [](const char* arg) {
            std::size_t consumed;
            const std::string value(arg);
            const auto result = std::stoll(value, &consumed);
            if (consumed != value.size() || result < 0 || result > std::numeric_limits<std::uint32_t>::max()) {
                throw std::invalid_argument("invalid memory probe argument");
            }
            return result;
        };
        const auto vertices = number(argv[3]), edges = number(argv[4]), checkpoints = number(argv[5]);
        if ((storage != "array" && storage != "list") || vertices < 2 || vertices > 5000 ||
            edges > 100000 || checkpoints > 100) throw std::invalid_argument("invalid memory probe settings");
        MemoryRequest request{MemoryRequest::Scenario::Sparse, storage == "array", static_cast<int>(vertices),
                              static_cast<int>(edges), static_cast<int>(checkpoints),
                              static_cast<std::uint32_t>(number(argv[6]))};
        if (scenario == "sparse" && edges >= vertices - 1 && edges <= MaxEdges(request.vertices) &&
            checkpoints == 0) {
            Sparse(request);
        } else if (scenario == "parallel" && vertices == 2 && checkpoints > 0 && edges >= checkpoints) {
            Parallel(request);
        } else if (scenario == "mixed" && edges == 0 && checkpoints > 0 && vertices >= checkpoints) {
            Mixed(request);
        } else {
            throw std::invalid_argument("invalid graph scenario or checkpoint settings");
        }
        if (live != 0) throw std::runtime_error("tracked allocations remain after graph destruction");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
