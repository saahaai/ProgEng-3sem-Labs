#include "Workspace.h"
#include "CoreModel.h"
#include "../core/algorithms/BFS.h"
#include "../core/algorithms/DFS.h"
#include "../core/algorithms/Coloring.h"
#include "../core/algorithms/Dijkstra.h"
#include "../core/algorithms/Prim.h"
#include "../core/algorithms/StronglyConnectedComponents.h"
#include "../core/algorithms/ConnectedComponents.h"

using namespace graph_algorithms;
static auto stringModel(const Document &d) {
    return Model<std::string, int>(
        d, [](const Vertex &v) { return v.data.toStdString(); }, [](const Link &e) { return e.weight; });
}
QVector<int> levels(const Document &d) {
    if (d.nodes.isEmpty() || (!d.directed && d.edges.size() != d.nodes.size() - 1))
        return {};
    auto m = stringModel(d);
    QVector<int> depth(d.nodes.size(), 0);
    if (!d.directed) {
        int root = 0, largest = 0;
        for (int i = 0; i < m.handles.size(); ++i) {
            auto n = m.handles[i].Lock();
            int degree = n->GetInDegree() + n->GetOutDegree();
            if (degree > largest) {
                root = i;
                largest = degree;
            }
        }
        auto paths = Dijkstra(m.graph, m.handles[root], [](int) { return 1; });
        for (int i = 0; i < depth.size(); ++i) {
            if (!paths.distances[i])
                return {};
            depth[i] = *paths.distances[i];
        }
        return depth;
    }
    try {
        TopologicalSort(m.graph).ForEach([&](const auto &h) {
            int level = depth[m.nodeIds.value(h.Lock().Get())];
            h.Lock()->ForEachOut([&](const auto &e) {
                auto &next = depth[m.nodeIds.value(e.Lock()->GetTo().Lock().Get())];
                next = std::max(next, level + 1);
            });
        });
    } catch (const InvalidArgumentException &) {
        return {};
    }
    return depth;
}
static Result analyze(const Document &d, int algorithm, int start, int end) {
    Result r;
    auto m = stringModel(d);
    auto &g = m.graph;
    if (algorithm <= 2)
        if (start < 0 || start >= m.handles.size())
            throw std::runtime_error("Выберите начальную вершину");
    r.headers = {"Вершина", "Результат"};
    auto mark = [&](int i, int color, QString label) {
        r.colors[i] = color;
        r.badges[i] = label;
        r.rows.append({d.nodes[i].name, label});
    };
    auto weight = [](int w) { return qint64(w); };
    if (algorithm == 0 || algorithm == 1 || algorithm == 6) {
        auto order = algorithm == 0   ? BFS(g, m.handles[start])
                     : algorithm == 1 ? DFS(g, m.handles[start])
                                      : TopologicalSort(g);
        int step = 0;
        order.ForEach(
            [&](const auto &h) { mark(m.nodeIds.value(h.Lock().Get()), 0, QString::number(++step)); });
        r.title = QString("В порядке обхода · %1").arg(step);
    } else if (algorithm == 2) {
        auto paths = Dijkstra(g, m.handles[start], weight);
        for (int i = 0; i < d.nodes.size(); ++i) {
            auto dist = paths.distances[i];
            mark(i, dist ? 0 : -1, dist ? QString::number(*dist) : "∞");
        }
        r.title = "Расстояния от " + d.nodes[start].name;
        if (end >= 0 && paths.distances[end]) {
            int v = end;
            while (paths.predecessors[v] >= 0) {
                int p = paths.predecessors[v];
                auto match = [&](const auto &h) {
                    auto e = h.Lock();
                    int i = m.edgeIds.value(e.Get());
                    const Link &l = d.edges[i];
                    if (((l.from == p && l.to == v) || (!d.directed && l.to == p && l.from == v)) &&
                        *paths.distances[v] - *paths.distances[p] == l.weight && !r.edges.contains(i))
                        return i;
                    return -1;
                };
                int chosen = -1;
                auto check = [&](const auto &h) {
                    if (chosen < 0)
                        chosen = match(h);
                };
                m.handles[v].Lock()->ForEachIn(check);
                if (!d.directed)
                    m.handles[v].Lock()->ForEachOut(check);
                if (chosen < 0)
                    throw std::runtime_error("Не удалось восстановить путь");
                r.edges.insert(chosen);
                v = p;
            }
            r.title += QString(" · путь до %1 = %2").arg(d.nodes[end].name).arg(*paths.distances[end]);
        }
    } else if (algorithm == 3) {
        auto forest = Prim(g, weight);
        r.headers = {"Ребро", "Вес"};
        r.title = QString("Вес леса · %1").arg(forest.totalWeight);
        for (int i = 0; i < forest.edges.GetSize(); ++i) {
            int e = m.edgeIds.value(forest.edges[i].Lock().Get());
            r.edges.insert(e);
            r.rows.append({d.edgeName(e), QString::number(d.edges[e].weight)});
        }
    } else if (algorithm == 4 || algorithm == 5) {
        auto groups = algorithm == 4 ? ConnectedComponents(g) : StronglyConnectedComponents(g);
        int k = 0;
        groups.ForEach([&](const auto &group) {
            group->ForEach(
                [&](const auto &h) { mark(m.nodeIds.value(h.Lock().Get()), k, QString::number(k + 1)); });
            ++k;
        });
        r.title = QString("Компоненты · %1").arg(k);
    } else {
        auto c = algorithm == 7 ? GreedyColoring(g) : WelshPowell(g);
        for (int i = 0; i < c.colors.GetSize(); ++i)
            mark(i, c.colors[i], QString::number(c.colors[i] + 1));
        r.title = QString("Использовано цветов · %1").arg(c.colorCount);
    }
    return r;
}

GraphWorkspace::GraphWorkspace() : Workspace(false, ::analyze) {}
