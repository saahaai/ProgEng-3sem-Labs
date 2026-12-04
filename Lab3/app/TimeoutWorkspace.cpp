#include "Workspace.h"
#include "CoreModel.h"
using namespace timeout_analysis;

static Result analyze(const Document &d, int, int, int) {
    Result r;
    Model<HandlerData, CallData> m(
        d,
        [](const Vertex &v) {
            return HandlerData{v.name.toStdString(), v.budget ? std::optional<int>(v.budget) : std::nullopt};
        },
        [](const Link &e) { return CallData{e.timeout, e.retries, e.delay}; });
    auto conflicts = AnalyzeTimeouts(m.graph);
    r.headers = {"Сверх, мс", "Вызов", "Допуск, мс", "Бюджет, мс", "Источник ограничения"};
    for (int i = 0; i < conflicts.GetSize(); ++i) {
        const auto &c = conflicts.GetRef(i);
        int v = m.nodeIds.value(c.handler.Lock().Get()), out = m.edgeIds.value(c.outgoing.Lock().Get());
        int in = c.incoming ? m.edgeIds.value(c.incoming->Lock().Get()) : -1;
        r.rows.append({QString::number(c.excess), d.edgeName(out), QString::number(c.allowedTime),
                       QString::number(c.outgoingBudget),
                       in < 0 ? "Внешний · " + d.nodes[v].name : "Входящий · " + d.edgeName(in)});
        r.conflicts.append({v, in, out});
        r.edges.insert(out);
    }
    r.title = r.rows.isEmpty() ? "В рамках принятой модели нарушений нет"
                               : QString("Конфликты · %1").arg(r.rows.size());
    return r;
}

TimeoutWorkspace::TimeoutWorkspace() : Workspace(true, ::analyze) {}
