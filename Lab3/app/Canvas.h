#pragma once
#include "Document.h"

class Canvas : public QGraphicsView {
    class Dot;
    class Arc;
    Document *doc = nullptr;
    QVector<Dot *> dots;
    QVector<Arc *> arcs;
    QVector<QVector<int>> incident;
    bool labels = true;
    void restyle();
    void moved(int);

  protected:
    void wheelEvent(QWheelEvent *) override;
    void drawBackground(QPainter *, const QRectF &) override;

  public:
    explicit Canvas(QWidget *parent = nullptr);
    void display(Document &);
    void fit();
    void showLabels(bool);
    void highlight(const Result &, int conflict = -1);
    std::function<void(int, int)> selected;
    Result result;
    int vertex = -1, edge = -1, activeConflict = -1;
};
