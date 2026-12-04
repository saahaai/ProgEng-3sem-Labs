#pragma once
#include "Document.h"

template <class T, class E> struct Model {
    Graph<T, E> graph;
    QVector<WeakPtr<const Node<T, E>>> handles;
    QHash<const void *, int> nodeIds, edgeIds;
    template <class N, class L> Model(const Document &d, N node, L edge) : graph(d.directed, d.array) {
        for (const auto &v : d.nodes) {
            auto h = graph.AddNode(node(v));
            nodeIds[h.Lock().Get()] = handles.size();
            handles.append(h);
        }
        for (int i = 0; i < d.edges.size(); ++i) {
            const auto &e = d.edges[i];
            auto h = graph.AddEdge(handles[e.from], handles[e.to], edge(e));
            edgeIds[h.Lock().Get()] = i;
        }
    }
};
