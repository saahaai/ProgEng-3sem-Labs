#include "../core/Graph.h"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <new>
#include <random>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

namespace {

int allocationsUntilFailure = -1;
void (*onAllocationFailure)() = nullptr;

void* Allocate(std::size_t bytes) {
    if (allocationsUntilFailure == 0) {
        allocationsUntilFailure = -1;
        if (onAllocationFailure) {
            onAllocationFailure();
        }
        throw std::bad_alloc();
    }
    if (allocationsUntilFailure > 0) {
        --allocationsUntilFailure;
    }
    if (void* memory = std::malloc(bytes == 0 ? 1 : bytes)) {
        return memory;
    }
    throw std::bad_alloc();
}

} // namespace

void* operator new(std::size_t bytes) { return Allocate(bytes); }
void* operator new[](std::size_t bytes) { return Allocate(bytes); }
void operator delete(void* memory) noexcept { std::free(memory); }
void operator delete[](void* memory) noexcept { std::free(memory); }
void operator delete(void* memory, std::size_t) noexcept { std::free(memory); }
void operator delete[](void* memory, std::size_t) noexcept { std::free(memory); }

namespace {

void Check(bool condition, const char* expression, int line) {
    if (!condition) {
        throw std::runtime_error("line " + std::to_string(line) + ": " + expression);
    }
}
#define CHECK(expression) Check(static_cast<bool>(expression), #expression, __LINE__)

template<class Exception, class Action>
void ExpectThrow(Action&& action) {
    try {
        action();
    } catch (const Exception&) {
        return;
    }
    throw std::runtime_error("expected exception was not thrown");
}

template<class Action>
bool FailAllocation(int after, Action&& action) {
    allocationsUntilFailure = after;
    try {
        action();
    } catch (const std::bad_alloc&) {
        allocationsUntilFailure = -1;
        return true;
    } catch (...) {
        allocationsUntilFailure = -1;
        throw;
    }
    allocationsUntilFailure = -1;
    return false;
}

using TestGraph = Graph<int, std::string>;
using TestNode = Node<int, std::string>;
using TestEdge = Edge<int, std::string>;
using NodeHandle = WeakPtr<const TestNode>;
using EdgeHandle = WeakPtr<const TestEdge>;

template<class Object>
constexpr bool IsNonTransferable =
    !std::is_copy_constructible_v<Object> && !std::is_copy_assignable_v<Object> &&
    !std::is_move_constructible_v<Object> && !std::is_move_assignable_v<Object>;

static_assert(IsNonTransferable<TestGraph>);
static_assert(IsNonTransferable<TestNode>);
static_assert(std::is_same_v<decltype(std::declval<TestGraph&>().AddNode(0)), NodeHandle>);
static_assert(std::is_same_v<decltype(std::declval<const TestGraph&>().GetNode(0)), NodeHandle>);
static_assert(std::is_same_v<decltype(std::declval<TestGraph&>().AddEdge(
    NodeHandle{}, NodeHandle{}, std::string{})), EdgeHandle>);
static_assert(std::is_same_v<decltype(std::declval<const TestNode&>().GetIn(0)), EdgeHandle>);
static_assert(std::is_same_v<decltype(std::declval<const TestNode&>().GetOut(0)), EdgeHandle>);
static_assert(std::is_same_v<decltype(std::declval<const TestEdge&>().GetFrom()), NodeHandle>);
static_assert(std::is_same_v<decltype(std::declval<const TestEdge&>().GetTo()), NodeHandle>);
static_assert(std::is_same_v<decltype(NodeHandle{}.Lock().Get()), const TestNode*>);
static_assert(std::is_same_v<decltype(EdgeHandle{}.Lock().Get()), const TestEdge*>);
static_assert(!std::is_constructible_v<ShrdPtr<TestNode>, ShrdPtr<const TestNode>>);
static_assert(!std::is_constructible_v<ShrdPtr<TestEdge>, ShrdPtr<const TestEdge>>);
static_assert(std::is_same_v<decltype(std::declval<const TestNode&>().GetData()), const int&>);
static_assert(std::is_same_v<decltype(std::declval<const TestEdge&>().GetData()), const std::string&>);

template<class T, class E>
void CheckTopology(const Graph<T, E>& graph, int expectedNodes, int expectedEdges) {
    std::vector<const Node<T, E>*> nodes;
    std::vector<const Edge<T, E>*> outgoing;
    std::vector<const Edge<T, E>*> incoming;
    graph.ForEachNode([&](const WeakPtr<const Node<T, E>>& weakNode) {
        auto node = weakNode.Lock();
        CHECK(node);
        nodes.push_back(node.Get());
        int index = 0;
        node->ForEachOut([&](const WeakPtr<const Edge<T, E>>& weakEdge) {
            auto edge = weakEdge.Lock();
            CHECK(edge);
            CHECK(edge->GetFrom().Lock().Get() == node.Get());
            CHECK(node->GetOut(index++).Lock().Get() == edge.Get());
            outgoing.push_back(edge.Get());
        });
        CHECK(index == node->GetOutDegree());
        index = 0;
        node->ForEachIn([&](const WeakPtr<const Edge<T, E>>& weakEdge) {
            auto edge = weakEdge.Lock();
            CHECK(edge);
            CHECK(edge->GetTo().Lock().Get() == node.Get());
            CHECK(node->GetIn(index++).Lock().Get() == edge.Get());
            incoming.push_back(edge.Get());
        });
        CHECK(index == node->GetInDegree());
    });
    CHECK(graph.GetNodeCount() == expectedNodes);
    CHECK(graph.GetEdgeCount() == expectedEdges);
    CHECK(static_cast<int>(nodes.size()) == expectedNodes);
    CHECK(static_cast<int>(outgoing.size()) == expectedEdges);
    CHECK(incoming.size() == outgoing.size());
    std::vector<const Edge<T, E>*> visited;
    graph.ForEachEdge([&](const WeakPtr<const Edge<T, E>>& edge) {
        visited.push_back(edge.Lock().Get());
    });
    CHECK(visited == outgoing);
    for (const auto* edge : outgoing) {
        CHECK(std::count(outgoing.begin(), outgoing.end(), edge) == 1);
        CHECK(std::count(incoming.begin(), incoming.end(), edge) == 1);
        CHECK(std::count(nodes.begin(), nodes.end(), edge->GetFrom().Lock().Get()) == 1);
        CHECK(std::count(nodes.begin(), nodes.end(), edge->GetTo().Lock().Get()) == 1);
    }
}

void Basics(bool directed, bool array) {
    TestGraph graph(directed, array);
    CHECK(graph.IsDirected() == directed);
    CheckTopology(graph, 0, 0);
    ExpectThrow<IndexOutOfRangeException>([&] { graph.GetNode(0); });
    auto a = graph.AddNode(7);
    auto b = graph.AddNode(7);
    auto c = graph.AddNode(8);
    auto isolated = graph.AddNode(9);
    CHECK(a.Lock().Get() != b.Lock().Get());
    CHECK(graph.GetNode(0).Lock().Get() == a.Lock().Get());
    CHECK(graph.GetNode(3).Lock().Get() == isolated.Lock().Get());
    ExpectThrow<IndexOutOfRangeException>([&] { graph.GetNode(-1); });
    ExpectThrow<IndexOutOfRangeException>([&] { graph.GetNode(4); });
    ExpectThrow<IndexOutOfRangeException>([&] { isolated.Lock()->GetOut(-1); });
    ExpectThrow<IndexOutOfRangeException>([&] { isolated.Lock()->GetIn(0); });
    ExpectThrow<InvalidArgumentException>([&] { graph.AddEdge(a, a, "loop"); });

    auto ab = graph.AddEdge(a, b, "ab");
    auto parallel = graph.AddEdge(a, b, "parallel");
    auto reverse = graph.AddEdge(b, a, "reverse");
    auto bc = graph.AddEdge(b, c, "bc");
    auto ca = graph.AddEdge(c, a, "ca");
    CheckTopology(graph, 4, 5);
    CHECK(a.Lock()->GetOut(0).Lock().Get() == b.Lock()->GetIn(0).Lock().Get());
    ExpectThrow<IndexOutOfRangeException>([&] { b.Lock()->GetIn(2); });
    ExpectThrow<IndexOutOfRangeException>([&] { a.Lock()->GetOut(2); });
    graph.SetNodeData(a, 11);
    graph.SetEdgeData(parallel, "changed");
    CHECK(a.Lock()->GetData() == 11 && b.Lock()->GetData() == 7);
    CHECK(parallel.Lock()->GetData() == "changed" && ab.Lock()->GetData() == "ab");
    graph.RemoveEdge(parallel);
    CHECK(parallel.Expired());
    CheckTopology(graph, 4, 4);
    graph.RemoveNode(b);
    CHECK(b.Expired() && ab.Expired() && reverse.Expired() && bc.Expired());
    CHECK(!ca.Expired());
    CheckTopology(graph, 3, 1);

    for (int i = 0; i < 64; ++i) {
        graph.AddEdge(a, c, "out");
        graph.AddEdge(isolated, a, "in");
    }
    CheckTopology(graph, 3, 129);
    graph.RemoveNode(a);
    CHECK(a.Expired() && ca.Expired());
    CheckTopology(graph, 2, 0);
    graph.RemoveNode(c);
    graph.RemoveNode(isolated);
    CheckTopology(graph, 0, 0);
}

void Membership(bool directed, bool array) {
    TestGraph graph(directed, array);
    TestGraph other(!directed, !array);
    auto a = graph.AddNode(1);
    auto b = graph.AddNode(2);
    auto x = other.AddNode(1);
    auto y = other.AddNode(2);
    auto foreign = other.AddEdge(x, y, "foreign");
    NodeHandle empty;
    EdgeHandle emptyEdge;
    auto gone = graph.AddNode(3);
    graph.RemoveNode(gone);
    auto edge = graph.AddEdge(a, b, "removed");
    auto heldEdge = edge.Lock();
    graph.RemoveEdge(edge);

    for (const auto& invalid : {empty, gone, x}) {
        ExpectThrow<InvalidArgumentException>([&] { graph.AddEdge(invalid, a, "bad"); });
        ExpectThrow<InvalidArgumentException>([&] { graph.AddEdge(a, invalid, "bad"); });
        ExpectThrow<InvalidArgumentException>([&] { graph.RemoveNode(invalid); });
        ExpectThrow<InvalidArgumentException>([&] { graph.SetNodeData(invalid, 0); });
    }
    for (const auto& invalid : {emptyEdge, edge, foreign}) {
        ExpectThrow<InvalidArgumentException>([&] { graph.RemoveEdge(invalid); });
        ExpectThrow<InvalidArgumentException>([&] { graph.SetEdgeData(invalid, "bad"); });
    }
    heldEdge.Reset();
    CHECK(edge.Expired());
    ExpectThrow<InvalidArgumentException>([&] { graph.RemoveEdge(edge); });
    ExpectThrow<InvalidArgumentException>([&] { graph.SetEdgeData(edge, "bad"); });
    auto heldNode = b.Lock();
    graph.RemoveNode(b);
    CHECK(!b.Expired());
    ExpectThrow<InvalidArgumentException>([&] { graph.AddEdge(a, b, "bad"); });
    ExpectThrow<InvalidArgumentException>([&] { graph.RemoveNode(b); });
    ExpectThrow<InvalidArgumentException>([&] { graph.SetNodeData(b, 0); });
    CHECK(heldNode->GetData() == 2);
    CheckTopology(graph, 1, 0);
    CheckTopology(other, 2, 1);
}

void CheckUnqPtrReset() {
    struct Probe {
        const UnqPtr<Probe>* owner = nullptr;
        const UnqPtr<Probe[]>* arrayOwner = nullptr;
        int* emptyOwnerCount = nullptr;

        ~Probe() {
            if (emptyOwnerCount && ((owner && !*owner) || (arrayOwner && !*arrayOwner))) {
                ++*emptyOwnerCount;
            }
        }
    };

    int emptyOwnerCount = 0;
    auto object = MakeUnq<Probe>();
    object->owner = &object;
    object->emptyOwnerCount = &emptyOwnerCount;
    object.Reset();
    CHECK(!object && emptyOwnerCount == 1);

    auto objects = MakeUnqArray<Probe>(2);
    for (int i = 0; i < 2; ++i) {
        objects[i].arrayOwner = &objects;
        objects[i].emptyOwnerCount = &emptyOwnerCount;
    }
    objects.Reset();
    CHECK(!objects && emptyOwnerCount == 3);
}

void Lifetime(bool directed, bool array) {
    CheckUnqPtrReset();
    NodeHandle a, b, ordinary;
    EdgeHandle edge, vanished;
    ShrdPtr<const TestNode> held;
    ShrdPtr<const TestEdge> heldEdge;
    {
        TestGraph graph(directed, array);
        a = graph.AddNode(1);
        b = graph.AddNode(2);
        ordinary = graph.AddNode(3);
        edge = graph.AddEdge(a, b, "held");
        vanished = graph.AddEdge(b, ordinary, "vanished");
        CHECK(a.UseCount() == 1 && b.UseCount() == 1);
        CHECK(edge.UseCount() == 2 && vanished.UseCount() == 2);
        held = a.Lock();
        heldEdge = edge.Lock();
        CHECK(a.UseCount() == 2 && edge.UseCount() == 3);
    }
    CHECK(!a.Expired() && a.UseCount() == 1);
    CHECK(b.Expired() && ordinary.Expired() && vanished.Expired());
    CHECK(edge.UseCount() == 2);
    CHECK(heldEdge->GetFrom().Lock().Get() == held.Get());
    CHECK(heldEdge->GetTo().Expired());
    CHECK(held->GetOutDegree() == 1);
    int visited = 0;
    held->ForEachOut([&](const EdgeHandle&) { ++visited; });
    CHECK(visited == 1);
    held.Reset();
    CHECK(a.Expired() && edge.UseCount() == 1);
    CHECK(heldEdge->GetFrom().Expired());
    heldEdge.Reset();
    CHECK(edge.Expired());
}

struct CallbackError {};

void Traversals(bool directed, bool array) {
    TestGraph graph(directed, array);
    TestGraph other(directed, array);
    auto a = graph.AddNode(1);
    auto b = graph.AddNode(2);
    auto edge = graph.AddEdge(a, b, "edge");
    auto source = a.Lock();
    auto destination = b.Lock();
    int calls = 0;
    destination->ForEachOut([&](const EdgeHandle&) { ++calls; });
    source->ForEachIn([&](const EdgeHandle&) { ++calls; });
    CHECK(calls == 0);

    const auto rejectMutation = [&] {
        ExpectThrow<InvalidArgumentException>([&] { graph.AddNode(3); });
        ExpectThrow<InvalidArgumentException>([&] { graph.AddEdge(b, a, "rejected"); });
        ExpectThrow<InvalidArgumentException>([&] { graph.RemoveNode(b); });
        ExpectThrow<InvalidArgumentException>([&] { graph.RemoveEdge(edge); });
        CHECK(graph.GetNodeCount() == 2 && graph.GetEdgeCount() == 1);
        CHECK(source->GetOut(0).Lock().Get() == edge.Lock().Get());
        CHECK(destination->GetIn(0).Lock().Get() == edge.Lock().Get());
        graph.SetNodeData(a, 10);
        graph.SetEdgeData(edge, "updated");
        other.AddNode(5);
        ++calls;
    };

    const auto exercise = [&](auto&& traverse, int expectedVisits) {
        const int before = calls;
        traverse([&](const auto&) {
            rejectMutation();
            int nested = 0;
            traverse([&](const auto&) { ++nested; });
            CHECK(nested == expectedVisits);
            ExpectThrow<CallbackError>([&] {
                traverse([](const auto&) { throw CallbackError{}; });
            });
            ExpectThrow<InvalidArgumentException>([&] { graph.RemoveNode(b); });
        });
        CHECK(calls == before + expectedVisits);
        ExpectThrow<CallbackError>([&] {
            traverse([](const auto&) { throw CallbackError{}; });
        });
        auto probe = graph.AddNode(-1);
        auto probeEdge = graph.AddEdge(b, probe, "probe");
        graph.RemoveEdge(probeEdge);
        graph.RemoveNode(probe);
    };

    exercise([&](const auto& callback) { graph.ForEachNode(callback); }, 2);
    exercise([&](const auto& callback) { graph.ForEachEdge(callback); }, 1);
    exercise([&](const auto& callback) { destination->ForEachIn(callback); }, 1);
    exercise([&](const auto& callback) { source->ForEachOut(callback); }, 1);
    graph.ForEachNode([&](const NodeHandle&) {
        graph.ForEachEdge([&](const EdgeHandle&) { rejectMutation(); });
    });
    CHECK(other.GetNodeCount() == calls);
    CHECK(source->GetData() == 10 && edge.Lock()->GetData() == "updated");
    CheckTopology(graph, 2, 1);
}

struct Payload {
    inline static int alive = 0;
    inline static bool failCopy = false;
    inline static bool failAssign = false;
    int value;

    explicit Payload(int value) : value(value) { ++alive; }
    Payload(const Payload& other) : value(other.value) {
        if (failCopy) {
            throw CallbackError{};
        }
        ++alive;
    }
    Payload(Payload&&) = delete;
    Payload& operator=(Payload&&) = delete;
    Payload& operator=(const Payload& other) {
        value = other.value;
        if (failAssign) {
            throw CallbackError{};
        }
        return *this;
    }
    ~Payload() { --alive; }
};

struct Label {
    explicit Label(int value) : value(value) {}
    Label(const Label&) = default;
    Label& operator=(const Label&) = delete;
    int value;
};

void PayloadExceptions(bool directed, bool array) {
    {
        Graph<Payload, Payload> graph(directed, array);
        const Payload one(1), two(2), changed(42);
        auto a = graph.AddNode(one);
        auto b = graph.AddNode(two);
        const int before = Payload::alive;
        Payload::failCopy = true;
        ExpectThrow<CallbackError>([&] { graph.AddNode(changed); });
        ExpectThrow<CallbackError>([&] { graph.AddEdge(a, b, changed); });
        Payload::failCopy = false;
        CHECK(Payload::alive == before);
        CheckTopology(graph, 2, 0);

        auto edge = graph.AddEdge(a, b, one);
        Payload::failAssign = true;
        ExpectThrow<CallbackError>([&] { graph.SetNodeData(a, changed); });
        ExpectThrow<CallbackError>([&] { graph.SetEdgeData(edge, changed); });
        Payload::failAssign = false;
        CHECK(a.Lock()->GetData().value == 42);
        CHECK(edge.Lock()->GetData().value == 42);
        CheckTopology(graph, 2, 1);
        graph.SetNodeData(a, two);
        graph.SetEdgeData(edge, two);
        CHECK(a.Lock()->GetData().value == 2 && edge.Lock()->GetData().value == 2);
    }
    CHECK(Payload::alive == 0);
    Graph<Label, int> readOnlyLabel(directed, array);
    auto a = readOnlyLabel.AddNode(Label(3));
    auto b = readOnlyLabel.AddNode(Label(4));
    CHECK(a.Lock()->GetData().value == 3);
    auto edge = readOnlyLabel.AddEdge(a, b, 5);
    CHECK(edge.Lock()->GetData() == 5);
    CheckTopology(readOnlyLabel, 2, 1);
}

const Node<int, int>* observedStart = nullptr;
const Node<int, int>* observedEnd = nullptr;
bool sawFirstAppend = false;

void ObserveAppend() {
    sawFirstAppend = observedStart->GetOutDegree() == 1 && observedEnd->GetInDegree() == 0;
}

void Allocation(bool directed, bool array) {
    Graph<int, int> graph(directed, array);
    bool nodeAdded = false;
    for (int after = 0; after < 32; ++after) {
        if (!FailAllocation(after, [&] { graph.AddNode(1); })) {
            nodeAdded = true;
            break;
        }
        CheckTopology(graph, 0, 0);
    }
    CHECK(nodeAdded);
    auto a = graph.GetNode(0);
    auto b = graph.AddNode(2);
    auto start = a.Lock();
    auto end = b.Lock();
    observedStart = start.Get();
    observedEnd = end.Get();
    bool rollbackExercised = false;
    bool edgeAdded = false;
    for (int after = 0; after < 32; ++after) {
        sawFirstAppend = false;
        onAllocationFailure = ObserveAppend;
        const bool failed = FailAllocation(after, [&] { graph.AddEdge(a, b, 3); });
        onAllocationFailure = nullptr;
        if (!failed) {
            edgeAdded = true;
            break;
        }
        rollbackExercised = rollbackExercised || sawFirstAppend;
        CheckTopology(graph, 2, 0);
        CHECK(start->GetOutDegree() == 0 && end->GetInDegree() == 0);
    }
    observedStart = nullptr;
    observedEnd = nullptr;
    CHECK(edgeAdded && rollbackExercised);
    CheckTopology(graph, 2, 1);
    auto edge = start->GetOut(0);
    bool removed = false;
    for (int after = 0; after < 32; ++after) {
        if (!FailAllocation(after, [&] { graph.RemoveEdge(edge); })) {
            removed = true;
            break;
        }
        CHECK(edge.UseCount() == 2);
        CheckTopology(graph, 2, 1);
    }
    CHECK(removed && edge.Expired());
    CheckTopology(graph, 2, 0);
}

bool PartialRemove(bool directed, bool array) {
    for (int after = 0; after < 32; ++after) {
        Graph<int, int> graph(directed, array);
        auto victim = graph.AddNode(1);
        auto a = graph.AddNode(2);
        auto b = graph.AddNode(3);
        auto first = graph.AddEdge(victim, a, 1);
        auto second = graph.AddEdge(b, victim, 2);
        if (!FailAllocation(after, [&] { graph.RemoveNode(victim); })) {
            CHECK(victim.Expired() && first.Expired() && second.Expired());
            CheckTopology(graph, 2, 0);
            return false;
        }
        const int remaining = graph.GetEdgeCount();
        CHECK(remaining == 1 || remaining == 2);
        CHECK(!victim.Expired() && !second.Expired());
        CHECK(first.Expired() == (remaining == 1));
        CheckTopology(graph, 3, remaining);
        if (remaining == 1) {
            graph.RemoveNode(victim);
            CheckTopology(graph, 2, 0);
            return true;
        }
    }
    throw std::runtime_error("allocation sweep did not reach a successful RemoveNode");
}

struct CopyCallback {
    void (*action)(void*);
    void* argument;

    CopyCallback(void (*action)(void*), void* argument) : action(action), argument(argument) {}
    CopyCallback(const CopyCallback& other) : action(other.action), argument(other.argument) {
        action(argument);
    }
};

void ReentrantAdd(bool directed, bool array) {
    using G = Graph<int, CopyCallback>;
    G graph(directed, array);
    auto from = graph.AddNode(1);
    auto to = graph.AddNode(2);
    struct Context {
        G& graph;
        decltype(to) target;
        bool attempted = false;
    } context{graph, to};
    const CopyCallback data([](void* argument) {
        auto& ctx = *static_cast<Context*>(argument);
        ctx.attempted = true;
        ctx.graph.RemoveNode(ctx.target);
    }, &context);

    ExpectThrow<InvalidArgumentException>([&] { graph.AddEdge(from, to, data); });
    CHECK(context.attempted && !to.Expired());
    CheckTopology(graph, 2, 0);

    const CopyCallback ordinary([](void*) {}, nullptr);
    auto edge = graph.AddEdge(from, to, ordinary);
    CheckTopology(graph, 2, 1);
    graph.RemoveEdge(edge);
    CHECK(edge.Expired());
    CheckTopology(graph, 2, 0);
}

struct DestroyCallback {
    void (*action)(void*);
    void* argument;
    bool& rejected;
    bool stored = false;

    DestroyCallback(void (*action)(void*), void* argument, bool& rejected)
        : action(action), argument(argument), rejected(rejected) {}
    DestroyCallback(const DestroyCallback& other)
        : action(other.action), argument(other.argument), rejected(other.rejected), stored(true) {}
    ~DestroyCallback() {
        if (stored) {
            try {
                action(argument);
            } catch (const InvalidArgumentException&) {
                rejected = true;
            }
        }
    }
};

void ReentrantRemove(bool directed, bool array) {
    using G = Graph<int, DestroyCallback>;
    struct Context {
        G* graph = nullptr;
        WeakPtr<const Node<int, DestroyCallback>> precedingNode;
        bool armed = false;
        bool rejected = false;
    } context;
    G graph(directed, array);
    auto earlier = graph.AddNode(1);
    auto target = graph.AddNode(2);
    auto later = graph.AddNode(3);
    context.graph = &graph;
    context.precedingNode = earlier;
    const DestroyCallback data([](void* argument) {
        auto& ctx = *static_cast<Context*>(argument);
        if (ctx.armed) {
            ctx.armed = false;
            ctx.graph->RemoveNode(ctx.precedingNode);
        }
    }, &context, context.rejected);

    auto edge = graph.AddEdge(target, later, data);
    context.armed = true;
    graph.RemoveNode(target);
    CHECK(context.rejected);
    CHECK(!earlier.Expired());
    CHECK(later.Lock());
    CHECK(target.Expired());
    CHECK(edge.Expired());
    CheckTopology(graph, 2, 0);
    graph.RemoveNode(earlier);
    CHECK(earlier.Expired());
    CheckTopology(graph, 1, 0);
}

using EdgeSequence = Sequence<ShrdPtr<TestEdge>>;

UnqPtr<EdgeSequence> CreateEdgeSequence(bool array) {
    if (array) {
        return MakeUnq<MutableArraySequence<ShrdPtr<TestEdge>>>();
    }
    return MakeUnq<MutableListSequence<ShrdPtr<TestEdge>>>();
}

void DirectNodeGuard(bool array) {
    auto flag = MakeShrd<bool>(false);
    auto first = MakeShrd<TestNode>(1, CreateEdgeSequence(array), CreateEdgeSequence(array), flag);
    auto second = MakeShrd<TestNode>(2, CreateEdgeSequence(array), CreateEdgeSequence(array), flag);
    auto edge = MakeShrd<TestEdge>("edge", first, second);
    first->AddOut(edge);
    second->AddIn(edge);
    const auto rejectMutation = [&](const EdgeHandle&) {
        CHECK(*flag);
        ExpectThrow<InvalidArgumentException>([&] { first->AddOut(edge); });
        ExpectThrow<InvalidArgumentException>([&] { second->AddIn(edge); });
        ExpectThrow<InvalidArgumentException>([&] { first->RemoveOut(0); });
        ExpectThrow<InvalidArgumentException>([&] { second->RemoveIn(0); });
    };
    first->ForEachOut(rejectMutation);
    CHECK(!*flag);
    ExpectThrow<CallbackError>([&] {
        second->ForEachIn([&](const EdgeHandle& current) {
            rejectMutation(current);
            throw CallbackError{};
        });
    });
    CHECK(!*flag && first->GetOutDegree() == 1 && second->GetInDegree() == 1);
    first->RemoveOut(0);
    second->RemoveIn(0);
    CHECK(first->GetOutDegree() == 0 && second->GetInDegree() == 0);
}

void RandomEdits(bool directed, bool array) {
    constexpr unsigned seed = 53121;
    std::mt19937 random(seed);
    TestGraph graph(directed, array);
    struct Vertex {
        NodeHandle handle;
        int id;
        int data;
    };
    struct Call {
        EdgeHandle handle;
        int from;
        int to;
        std::string data;
    };
    std::vector<Vertex> nodes;
    std::vector<Call> edges;
    const auto pick = [&](std::size_t size) { return random() % size; };
    for (int step = 0; step < 700; ++step) {
        const auto operation = random() % 6;
        try {
            if (nodes.size() < 2 || (operation == 0 && nodes.size() < 24)) {
                const int data = static_cast<int>(random() % 7);
                nodes.push_back({graph.AddNode(data), step, data});
            } else if (operation == 1) {
                const auto& from = nodes[pick(nodes.size())];
                const auto& to = nodes[pick(nodes.size())];
                if (from.id == to.id) {
                    ExpectThrow<InvalidArgumentException>([&] { graph.AddEdge(from.handle, to.handle, "loop"); });
                } else {
                    const auto data = std::to_string(step);
                    edges.push_back({graph.AddEdge(from.handle, to.handle, data), from.id, to.id, data});
                }
            } else if (operation == 2) {
                const auto index = pick(nodes.size());
                const auto removed = nodes[index];
                graph.RemoveNode(removed.handle);
                CHECK(removed.handle.Expired());
                edges.erase(std::remove_if(edges.begin(), edges.end(), [&](const Call& edge) {
                    if (edge.from != removed.id && edge.to != removed.id) return false;
                    CHECK(edge.handle.Expired());
                    return true;
                }), edges.end());
                nodes.erase(nodes.begin() + index);
            } else if (operation == 3) {
                auto& vertex = nodes[pick(nodes.size())];
                vertex.data = static_cast<int>(random() % 7);
                graph.SetNodeData(vertex.handle, vertex.data);
            } else if (!edges.empty() && operation == 4) {
                const auto index = pick(edges.size());
                graph.RemoveEdge(edges[index].handle);
                CHECK(edges[index].handle.Expired());
                edges.erase(edges.begin() + index);
            } else if (!edges.empty() && operation == 5) {
                auto& edge = edges[pick(edges.size())];
                edge.data = std::to_string(step);
                graph.SetEdgeData(edge.handle, edge.data);
            }

            CheckTopology(graph, static_cast<int>(nodes.size()), static_cast<int>(edges.size()));
            for (std::size_t i = 0; i < nodes.size(); ++i) {
                const auto node = graph.GetNode(static_cast<int>(i)).Lock();
                CHECK(node.Get() == nodes[i].handle.Lock().Get());
                CHECK(node->GetData() == nodes[i].data);
            }
            graph.ForEachEdge([&](const EdgeHandle& handle) {
                const auto edge = handle.Lock();
                const auto expected = std::find_if(edges.begin(), edges.end(), [&](const Call& entry) {
                    return entry.handle.Lock().Get() == edge.Get();
                });
                CHECK(expected != edges.end());
                const auto hasEndpoint = [&](int id, const NodeHandle& endpoint) {
                    return std::any_of(nodes.begin(), nodes.end(), [&](const Vertex& vertex) {
                        return vertex.id == id && vertex.handle.Lock().Get() == endpoint.Lock().Get();
                    });
                };
                CHECK(hasEndpoint(expected->from, edge->GetFrom()));
                CHECK(hasEndpoint(expected->to, edge->GetTo()));
                CHECK(edge->GetData() == expected->data);
            });
        } catch (const std::exception& error) {
            throw std::runtime_error("seed " + std::to_string(seed) + ", step " +
                                     std::to_string(step) + ", operation " +
                                     std::to_string(operation) + ": " + error.what());
        }
    }
}

} // namespace

int main(int argc, char** argv) {
    if (argc != 4) {
        return 2;
    }
    const std::string storage = argv[1], mode = argv[2], scenario = argv[3];
    const bool array = storage == "array";
    const bool directed = mode == "directed";
    try {
        if (scenario == "basics") {
            Basics(directed, array);
        } else if (scenario == "membership") {
            Membership(directed, array);
        } else if (scenario == "lifetime") {
            Lifetime(directed, array);
        } else if (scenario == "traversals") {
            Traversals(directed, array);
        } else if (scenario == "payload") {
            PayloadExceptions(directed, array);
        } else if (scenario == "allocation") {
            Allocation(directed, array);
        } else if (scenario == "partial_remove") {
            if (!PartialRemove(directed, array)) {
                std::cout << "No allocation failure between edge removals with this standard library\n";
                return 77;
            }
        } else if (scenario == "reentrant_add") {
            ReentrantAdd(directed, array);
        } else if (scenario == "reentrant_remove") {
            ReentrantRemove(directed, array);
        } else if (scenario == "direct_node_guard") {
            DirectNodeGuard(array);
        } else if (scenario == "random_edits") {
            RandomEdits(directed, array);
        } else {
            return 2;
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    } catch (...) {
        std::cerr << "unexpected exception\n";
        return 1;
    }
}
