#include "Document.h"
using namespace graph_algorithms;
using namespace timeout_analysis;

static void require(bool ok, const char *message) {
    if (!ok)
        throw std::runtime_error(message);
}
static int number(QJsonObject o, QString key, int minimum = INT_MIN) {
    auto v = o.value(key);
    double n = v.toDouble();
    require(v.isDouble() && n >= minimum && n <= INT_MAX && n == int(n), "Некорректное целое число в JSON");
    return int(n);
}
QString Document::edgeName(int i) const {
    const auto &e = edges[i];
    return QString("%1 %2 %3 · #%4")
        .arg(nodes[e.from].name, directed ? "→" : "—", nodes[e.to].name)
        .arg(i + 1);
}
Document Document::load(const QString &path, bool timed) {
    QFile f(path);
    require(f.open(QIODevice::ReadOnly), "Не удалось открыть файл");
    const auto o = QJsonDocument::fromJson(f.readAll()).object();
    require(number(o, "version") == 1 && o["type"] == (timed ? "timeout" : "graph") &&
                o["directed"].isBool() && (o["storage"] == "array" || o["storage"] == "list") &&
                o["nodes"].isArray() && o["edges"].isArray(),
            "Неверный формат документа");
    Document d;
    d.timed = timed;
    d.directed = o["directed"].toBool();
    d.array = o["storage"] == "array";
    require(!timed || d.directed, "Вызовы должны быть направленными");
    d.title = o["title"].toString();
    d.description = o["description"].toString();
    QHash<int, int> ids;
    for (auto v : o["nodes"].toArray()) {
        auto n = v.toObject();
        Vertex vertex;
        vertex.id = number(n, "id", 0);
        vertex.name = n["name"].toString().trimmed();
        require(!ids.contains(vertex.id) && !vertex.name.isEmpty(), "Повтор ID или пустое имя вершины");
        require(!n.contains("data") || n["data"].isString(), "Поле data должно быть строкой");
        vertex.data = n.value("data").toString(vertex.name);
        if (timed && n.contains("budget"))
            vertex.budget = number(n, "budget", 1);
        if (n.contains("x") || n.contains("y")) {
            require(n["x"].isDouble() && n["y"].isDouble() && std::abs(n["x"].toDouble()) <= 1e7 &&
                        std::abs(n["y"].toDouble()) <= 1e7,
                    "Некорректные координаты");
            vertex.position = QPointF(n["x"].toDouble(), n["y"].toDouble());
        }
        ids.insert(vertex.id, d.nodes.size());
        d.nodes.append(vertex);
    }
    for (auto v : o["edges"].toArray()) {
        auto n = v.toObject();
        Link e;
        e.from = ids.value(number(n, "from"), -1);
        e.to = ids.value(number(n, "to"), -1);
        require(e.from >= 0 && e.to >= 0 && e.from != e.to, "Неизвестная вершина или петля");
        if (timed) {
            e.timeout = number(n, "timeout", 1);
            e.retries = number(n, "retries", 0);
            e.delay = number(n, "delay", 0);
        } else
            e.weight = number(n, "weight");
        d.edges.append(e);
    }
    return d;
}
void Document::save(const QString &path) const {
    QJsonArray vs, es;
    for (const auto &v : nodes) {
        QJsonObject o{{"id", v.id}, {"name", v.name}};
        if (!timed)
            o["data"] = v.data;
        if (v.budget)
            o["budget"] = v.budget;
        if (v.position) {
            o["x"] = v.position->x();
            o["y"] = v.position->y();
        }
        vs.append(o);
    }
    for (const auto &e : edges) {
        QJsonObject o{{"from", nodes[e.from].id}, {"to", nodes[e.to].id}};
        if (timed) {
            o["timeout"] = e.timeout;
            o["retries"] = e.retries;
            o["delay"] = e.delay;
        } else
            o["weight"] = e.weight;
        es.append(o);
    }
    auto bytes = QJsonDocument(QJsonObject{{"version", 1},
                                           {"type", timed ? "timeout" : "graph"},
                                           {"directed", directed},
                                           {"storage", array ? "array" : "list"},
                                           {"title", title},
                                           {"description", description},
                                           {"nodes", vs},
                                           {"edges", es}})
                     .toJson();
    QSaveFile f(path);
    require(f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size() && f.commit(),
            "Ошибка записи файла");
}

template <class G, class ReadNode, class ReadEdge>
static void importGenerated(Document &d, const G &graph, ReadNode node, ReadEdge edge) {
    QHash<const void *, int> ids;
    graph.ForEachNode([&](const auto &h) {
        auto n = h.Lock();
        int i = d.nodes.size();
        ids[n.Get()] = i;
        Vertex v = node(n->GetData());
        v.id = i;
        d.nodes.append(v);
    });
    graph.ForEachEdge([&](const auto &h) {
        auto p = h.Lock();
        Link e = edge(p->GetData());
        e.from = ids.value(p->GetFrom().Lock().Get());
        e.to = ids.value(p->GetTo().Lock().Get());
        d.edges.append(e);
    });
}
Document Document::generate(bool timed, bool directed, bool array, int topology, int size, double density,
                            unsigned seed) {
    Document d;
    d.timed = timed;
    d.directed = timed || directed;
    d.array = array;
    d.title = "Сгенерированный граф";
    if (timed) {
        auto g = GenerateTimeoutGraph({size, array, density, seed, TimeoutGenerationMode(topology)});
        importGenerated(
            d, *g,
            [](auto h) {
                return Vertex{0, QString::fromStdString(h.name), h.externalBudget.value_or(0), {}, {}};
            },
            [](CallData c) { return Link{0, 0, 1, c.timeout, c.retries, c.delay}; });
    } else {
        auto g = GenerateGraph(
            {GraphTopology(topology), size, directed, array, density, seed},
            [](int i) { return std::to_string(i + 1); },
            [](int a, int b) { return 1 + (a * 7 + b * 3) % 19; });
        importGenerated(
            d, *g,
            [](auto s) { return Vertex{0, QString::fromStdString(s), 0, {}, QString::fromStdString(s)}; },
            [](int w) { return Link{0, 0, w}; });
    }
    return d;
}
