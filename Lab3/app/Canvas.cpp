#include "Canvas.h"
#include <cmath>

static QColor groupColor(int i) {
    return i < 0 ? QColor("#687683") : QColor::fromHsv((204 + i * 137) % 360, 155, 226);
}
class Canvas::Dot : public QGraphicsItem {
  public:
    Canvas *view;
    int i;
    Dot(Canvas *v, int index) : view(v), i(index) {
        setFlags(ItemIsMovable | ItemIsSelectable | ItemSendsGeometryChanges);
        setZValue(2);
        setCursor(Qt::OpenHandCursor);
        setToolTip(v->doc->nodes[i].name);
    }
    QRectF boundingRect() const override { return {-77, -24, 154, 75}; }
    QPainterPath shape() const override {
        QPainterPath p;
        p.addEllipse(QPointF(), 22, 22);
        p.addRoundedRect(QRectF(-72, 24, 144, 24), 5, 5);
        return p;
    }
    void paint(QPainter *p, const QStyleOptionGraphicsItem *, QWidget *) override {
        auto &d = *view->doc;
        bool focus = isSelected() ||
                     (view->activeConflict >= 0 && view->result.conflicts[view->activeConflict].node == i);
        QColor c = view->result.colors.contains(i) ? groupColor(view->result.colors[i]) : QColor("#81aef2");
        p->setPen(QPen(focus ? QColor("#ffffff") : c, focus ? 3 : 1.7));
        p->setBrush(c.darker(370));
        p->drawEllipse(QPointF(), 21, 21);
        QFont f = p->font();
        f.setPixelSize(14);
        f.setBold(true);
        p->setFont(f);
        p->setPen("#edf4ff");
        p->drawText(QRectF(-20, -18, 40, 36), Qt::AlignCenter,
                    view->result.badges.value(
                        i, d.nodes[i].name.size() <= 3 ? d.nodes[i].name : QString::number(d.nodes[i].id)));
        f.setPixelSize(13);
        p->setFont(f);
        const bool shortName = !view->result.badges.contains(i) && d.nodes[i].name.size() <= 3;
        if (shortName && (!d.timed || !d.nodes[i].budget))
            return;
        QString subtitle = shortName ? QString() : d.nodes[i].name;
        if (d.timed && d.nodes[i].budget)
            subtitle += (shortName ? QString("Лимит %1 мс") : QString(" · %1 мс")).arg(d.nodes[i].budget);
        QString label = p->fontMetrics().elidedText(subtitle, Qt::ElideRight, 138);
        auto w = p->fontMetrics().horizontalAdvance(label) + 14;
        p->setPen(Qt::NoPen);
        p->setBrush(QColor("#182536"));
        p->drawRoundedRect(QRectF(-w / 2., 24, w, 22), 6, 6);
        p->setPen("#edf4ff");
        p->drawText(QRectF(-74, 24, 148, 22), Qt::AlignCenter, label);
    }
    QVariant itemChange(GraphicsItemChange change, const QVariant &value) override {
        if (change == ItemPositionHasChanged && view->dots.size() > i)
            view->moved(i);
        return QGraphicsItem::itemChange(change, value);
    }
};
class Canvas::Arc : public QGraphicsPathItem {
  public:
    Canvas *view;
    int i;
    double offset;
    QGraphicsPolygonItem *arrow;
    QGraphicsSimpleTextItem *label;
    Arc(Canvas *v, int id, double bend) : view(v), i(id), offset(bend) {
        setFlag(ItemIsSelectable);
        arrow = new QGraphicsPolygonItem(this);
        label = new QGraphicsSimpleTextItem(this);
        for (auto child : childItems())
            child->setAcceptedMouseButtons(Qt::NoButton);
        const auto &e = v->doc->edges[i];
        label->setText(v->doc->timed ? QString("%1 мс").arg(e.timeout) +
                                           (e.retries ? QString(" × %1").arg(1LL + e.retries) : QString())
                                     : QString::number(e.weight));
        QFont font;
        font.setPixelSize(12);
        font.setBold(true);
        label->setFont(font);
        label->setBrush(QColor("#cddbef"));
        setToolTip(v->doc->edgeName(i));
        updateGeometry();
    }
    QPainterPath shape() const override {
        QPainterPathStroker s;
        s.setWidth(13);
        return s.createStroke(path());
    }
    void updateGeometry() {
        const auto &e = view->doc->edges[i];
        auto a = view->dots[e.from]->pos(), b = view->dots[e.to]->pos();
        QLineF l(a, b);
        if (l.length() < 1) {
            setPath({});
            arrow->setPolygon({});
            return;
        }
        QPointF delta = (b - a) / l.length(), normal(-delta.y(), delta.x());
        auto center = (a + b) / 2 + normal * offset;
        auto unit = [](QPointF v) { return v / std::max(1., std::hypot(v.x(), v.y())); };
        auto start = a + unit(center - a) * 22, end = b + unit(center - b) * 24;
        QPainterPath p(start);
        p.quadTo(center, end);
        setPath(p);
        auto dir = unit(end - center), side = QPointF(-dir.y(), dir.x());
        arrow->setPolygon(QPolygonF{end, end - dir * 12 + side * 5, end - dir * 12 - side * 5});
        arrow->setVisible(view->doc->directed);
        label->setPos(p.pointAtPercent(.52) - QPointF(label->boundingRect().width() / 2, 18));
    }
    void style() {
        bool conflict = view->doc->timed && view->result.edges.contains(i);
        const auto &e = view->doc->edges[i];
        bool focus = isSelected() || view->vertex == e.from || view->vertex == e.to;
        if (view->activeConflict >= 0) {
            auto f = view->result.conflicts[view->activeConflict];
            focus = i == f.incoming || i == f.outgoing;
        }
        QColor c = conflict                         ? QColor("#ff756f")
                   : view->result.edges.contains(i) ? QColor("#5edbc1")
                   : focus                          ? QColor("#8ec5ff")
                                                    : QColor("#546881");
        setPen(QPen(c, focus ? 4 : view->result.edges.contains(i) ? 3 : 1.8));
        arrow->setBrush(c);
        arrow->setPen(Qt::NoPen);
        label->setVisible(view->labels);
        setZValue(focus ? 1 : 0);
    }
};
Canvas::Canvas(QWidget *parent) : QGraphicsView(parent) {
    setScene(new QGraphicsScene(this));
    setRenderHint(QPainter::Antialiasing);
    setDragMode(ScrollHandDrag);
    setTransformationAnchor(AnchorUnderMouse);
    setFrameShape(QFrame::NoFrame);
    connect(scene(), &QGraphicsScene::selectionChanged, this, [this] {
        vertex = edge = -1;
        activeConflict = -1;
        for (auto *item : scene()->selectedItems()) {
            if (auto *n = dynamic_cast<Dot *>(item))
                vertex = n->i;
            if (auto *e = dynamic_cast<Arc *>(item))
                edge = e->i;
        }
        restyle();
        if (selected)
            selected(vertex, edge);
    });
}
void Canvas::display(Document &d) {
    QSignalBlocker block(scene());
    scene()->clear();
    dots.clear();
    arcs.clear();
    incident.clear();
    doc = &d;
    result = {};
    activeConflict = vertex = edge = -1;
    incident.resize(d.nodes.size());
    QVector<int> depth;
    if (std::any_of(d.nodes.begin(), d.nodes.end(), [](auto &v) { return !v.position; }))
        depth = levels(d);
    QVector<QPointF> layered(depth.size());
    if (!depth.isEmpty()) {
        QVector<QVector<int>> layers(*std::max_element(depth.begin(), depth.end()) + 1),
            parents(depth.size());
        for (int i = 0; i < depth.size(); ++i)
            layers[depth[i]].append(i);
        for (const auto &e : d.edges) {
            if (depth[e.from] < depth[e.to])
                parents[e.to].append(e.from);
            else if (depth[e.to] < depth[e.from])
                parents[e.from].append(e.to);
        }
        QVector<double> centers(depth.size());
        for (int l = 0; l < layers.size(); ++l) {
            auto &layer = layers[l];
            for (int v : layer) {
                for (int p : parents[v])
                    centers[v] += layered[p].y();
                if (!parents[v].isEmpty())
                    centers[v] /= parents[v].size();
            }
            std::stable_sort(layer.begin(), layer.end(),
                             [&](int a, int b) { return centers[a] < centers[b]; });
            for (int j = 0; j < layer.size(); ++j)
                layered[layer[j]] = {l * 205., (j - (layer.size() - 1) / 2.) * 104};
        }
    }
    for (int i = 0; i < d.nodes.size(); ++i) {
        auto *dot = new Dot(this, i);
        scene()->addItem(dot);
        double angle = 6.283185 * i / std::max<qsizetype>(1, d.nodes.size()),
               radius = std::max(130., d.nodes.size() * 28.);
        QPointF pos = depth.isEmpty() ? QPointF(radius * cos(angle), radius * sin(angle)) : layered[i];
        dot->setPos(d.nodes[i].position.value_or(pos));
        d.nodes[i].position = dot->pos();
        dots.append(dot);
    }
    using Pair = QPair<int, int>;
    QHash<Pair, int> count, seen;
    for (const auto &e : d.edges)
        ++count[qMakePair(std::min(e.from, e.to), std::max(e.from, e.to))];
    for (int i = 0; i < d.edges.size(); ++i) {
        const auto &e = d.edges[i];
        Pair k = {std::min(e.from, e.to), std::max(e.from, e.to)};
        double bend = (seen[k]++ - (count[k] - 1) / 2.) * 70 * (e.from < e.to ? 1 : -1);
        auto *arc = new Arc(this, i, bend);
        arcs.append(arc);
        scene()->addItem(arc);
        arc->style();
        incident[e.from].append(i);
        incident[e.to].append(i);
    }
    fit();
}
void Canvas::moved(int i) {
    doc->nodes[i].position = dots[i]->pos();
    for (int e : incident[i])
        arcs[e]->updateGeometry();
}
void Canvas::fit() {
    auto bounds = scene()->itemsBoundingRect().adjusted(-40, -55, 40, 55);
    setSceneRect(bounds.adjusted(-400, -400, 400, 400));
    fitInView(bounds, Qt::KeepAspectRatio);
}
void Canvas::wheelEvent(QWheelEvent *e) {
    double z = std::pow(1.0015, e->angleDelta().y());
    if (transform().m11() * z > .012 && transform().m11() * z < 6)
        scale(z, z);
    e->accept();
}
void Canvas::restyle() {
    for (auto *arc : arcs)
        arc->style();
    viewport()->update();
}
void Canvas::showLabels(bool on) {
    labels = on;
    restyle();
}
void Canvas::highlight(const Result &r, int conflict) {
    result = r;
    activeConflict = conflict;
    restyle();
}
void Canvas::drawBackground(QPainter *p, const QRectF &r) {
    p->fillRect(r, QColor("#101923"));
    p->setPen(QPen(QColor("#2c394b"), 0));
    double step = 25;
    while (step * transform().m11() < 12)
        step *= 4;
    for (double x = std::floor(r.left() / step) * step; x < r.right(); x += step)
        for (double y = std::floor(r.top() / step) * step; y < r.bottom(); y += step)
            p->drawPoint(QPointF(x, y));
}
