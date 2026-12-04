#pragma once
#include <QtWidgets>
#include "../core/application/TimeoutGraphGenerator.h"

struct Vertex {
    int id = 0;
    QString name;
    int budget = 0;
    std::optional<QPointF> position;
    QString data;
};
struct Link {
    int from = 0, to = 0;
    int weight = 1, timeout = 50, retries = 0, delay = 0;
    qint64 total() const { return (1LL + retries) * timeout + qint64(retries) * delay; }
};
struct Document {
    bool timed = false, directed = false, array = true;
    QString title, description;
    QVector<Vertex> nodes;
    QVector<Link> edges;
    QString edgeName(int i) const;
    static Document load(const QString &path, bool timed);
    void save(const QString &path) const;
    static Document generate(bool timed, bool directed, bool array, int topology, int size, double density,
                             unsigned seed);
};
struct Finding {
    int node, incoming, outgoing;
};
struct Result {
    QString title;
    QStringList headers;
    QList<QStringList> rows;
    QHash<int, int> colors;
    QHash<int, QString> badges;
    QSet<int> edges;
    QVector<Finding> conflicts;
};
QVector<int> levels(const Document &);
