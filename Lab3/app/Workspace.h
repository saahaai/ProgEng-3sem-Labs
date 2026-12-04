#pragma once
#include "Canvas.h"

class Workspace : public QWidget {
    using Analyze = Result (*)(const Document &, int, int, int);
    Analyze analyze;
    bool timed;
    Document doc;
    Result result;
    QComboBox *examples, *algorithm, *start, *end, *storage, *direction;
    QLabel *title, *counts, *info, *summary, *description;
    QTableView *table;
    class Rows;
    Rows *model;
    Canvas *canvas;
    QCheckBox *labels;
    void refresh();
    void inspect(int, int);
    void edit(bool isEdge, bool existing);
    void erase();
    void generate();
    void run();
    void loadExample();

  protected:
    Workspace(bool timed, Analyze analyze);

  public:
    void showExample(int index);
    void fit() { canvas->fit(); }
};

class GraphWorkspace final : public Workspace {
  public:
    GraphWorkspace();
};
class TimeoutWorkspace final : public Workspace {
  public:
    TimeoutWorkspace();
};
