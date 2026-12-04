#include "Workspace.h"

class Workspace::Rows : public QAbstractTableModel {
    Result snapshot;

  public:
    explicit Rows(QObject *parent) : QAbstractTableModel(parent) {}
    void setResult(const Result &value) {
        beginResetModel();
        snapshot = value;
        endResetModel();
    }
    int rowCount(const QModelIndex &parent = {}) const override {
        return parent.isValid() ? 0 : snapshot.rows.size();
    }
    int columnCount(const QModelIndex &parent = {}) const override {
        return parent.isValid() ? 0 : snapshot.headers.size();
    }
    QVariant data(const QModelIndex &index, int role) const override {
        if (!index.isValid())
            return {};
        if (role == Qt::DisplayRole)
            return snapshot.rows[index.row()][index.column()];
        if (role == Qt::ForegroundRole && index.column() == 0 && !snapshot.conflicts.isEmpty())
            return QColor("#f07a72");
        return {};
    }
    QVariant headerData(int section, Qt::Orientation axis, int role) const override {
        if (role == Qt::DisplayRole && axis == Qt::Horizontal)
            return snapshot.headers.value(section);
        return {};
    }
};

namespace {
template <class Work> auto withProgress(QWidget *parent, QString message, bool large, Work work) {
    if (!large)
        return work();
    using Output = decltype(work());
    std::optional<Output> output;
    std::exception_ptr error;
    QProgressDialog dialog(message, QString(), 0, 0, parent);
    dialog.setWindowModality(Qt::ApplicationModal);
    dialog.setCancelButton(nullptr);
    dialog.setMinimumDuration(0);
    auto thread = std::unique_ptr<QThread>(QThread::create([&] {
        try {
            output = work();
        } catch (...) {
            error = std::current_exception();
        }
    }));
    QObject::connect(thread.get(), &QThread::finished, &dialog, &QDialog::accept, Qt::QueuedConnection);
    thread->start();
    dialog.exec();
    thread->wait();
    if (error)
        std::rethrow_exception(error);
    return std::move(*output);
}

QLabel *heading(QString s) {
    auto *l = new QLabel(s);
    l->setObjectName("section");
    l->setTextFormat(Qt::PlainText);
    return l;
}
QLabel *wrap(QString s = {}) {
    auto *l = new QLabel(s);
    l->setWordWrap(true);
    l->setTextFormat(Qt::PlainText);
    return l;
}
QSpinBox *spin(int v, int min = 0, int max = INT_MAX) {
    auto *s = new QSpinBox;
    s->setRange(min, max);
    s->setValue(v);
    return s;
}
QComboBox *combo(QStringList choices) {
    auto *c = new QComboBox;
    c->addItems(choices);
    return c;
}
QScrollArea *side(QWidget *w) {
    auto *s = new QScrollArea;
    s->setWidget(w);
    s->setWidgetResizable(true);
    s->setFrameShape(QFrame::NoFrame);
    s->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    return s;
}
bool acceptForm(QDialog &dialog, QFormLayout *form) {
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    form->addRow(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    return dialog.exec() == QDialog::Accepted;
}
} // namespace
Workspace::Workspace(bool mode, Analyze compute) : analyze(compute), timed(mode) {
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    auto *split = new QSplitter;
    layout->addWidget(split);
    auto *left = new QWidget;
    auto *inputs = new QVBoxLayout(left);
    inputs->setContentsMargins(16, 17, 16, 16);
    inputs->setSpacing(9);
    auto *center = new QWidget;
    auto *middle = new QVBoxLayout(center);
    middle->setContentsMargins(0, 10, 0, 6);
    auto *right = new QWidget;
    auto *output = new QVBoxLayout(right);
    output->setContentsMargins(14, 17, 14, 16);
    split->addWidget(side(left));
    split->addWidget(center);
    split->addWidget(side(right));
    split->setStretchFactor(1, 1);
    split->setSizes({209, 670, 326});
    auto action = [this](QLayout *box, QString text, auto fn) {
        auto *b = new QPushButton(text);
        box->addWidget(b);
        connect(b, &QPushButton::clicked, this, [this, fn] {
            try {
                fn();
            } catch (const std::exception &e) {
                QMessageBox::warning(this, "GraphLab", QString::fromUtf8(e.what()));
            }
        });
        return b;
    };
    inputs->addWidget(heading("ИСТОЧНИК ДАННЫХ"));
    examples = new QComboBox;
    QString prefix = timed ? "t" : "g";
    for (const auto &file : QDir(":/app/examples").entryList({prefix + "*.json"}, QDir::Files, QDir::Name)) {
        QString path = ":/app/examples/" + file;
        auto d = Document::load(path, timed);
        examples->addItem(d.title, path);
    }
    examples->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    inputs->addWidget(examples);
    action(inputs, "Открыть пример", [this] { loadExample(); });
    description = wrap();
    inputs->addWidget(description);
    auto *files = new QHBoxLayout;
    inputs->addLayout(files);
    action(files, "Загрузить", [this] {
        auto p = QFileDialog::getOpenFileName(this, "Загрузить граф", {}, "JSON (*.json)");
        if (!p.isEmpty()) {
            doc = Document::load(p, timed);
            refresh();
        }
    });
    action(files, "Сохранить", [this] {
        auto p = QFileDialog::getSaveFileName(this, "Сохранить граф", doc.title + ".json", "JSON (*.json)");
        if (!p.isEmpty())
            doc.save(p);
    });
    inputs->addSpacing(9);
    inputs->addWidget(heading("НОВЫЙ ГРАФ"));
    storage = combo({"Динамический массив", "Связный список"});
    direction = combo({"Ориентированный", "Неориентированный"});
    inputs->addWidget(storage);
    if (!timed)
        inputs->addWidget(direction);
    else {
        direction->setParent(left);
        direction->hide();
    }
    action(inputs, "Создать пустой", [this] {
        Document d;
        d.title = "Новый граф";
        d.timed = timed;
        d.directed = timed || direction->currentIndex() == 0;
        d.array = storage->currentIndex() == 0;
        doc = d;
        refresh();
    });
    action(inputs, "Сгенерировать…", [this] { generate(); });
    inputs->addSpacing(9);
    inputs->addWidget(heading("РЕДАКТИРОВАНИЕ"));
    action(inputs, timed ? "+  Обработчик" : "+  Вершина", [this] { edit(false, false); });
    action(inputs, timed ? "+  Вызов" : "+  Ребро", [this] { edit(true, false); });
    action(inputs, "Изменить выбранное", [this] { edit(canvas->edge >= 0, true); });
    action(inputs, "Удалить выбранное", [this] { erase(); });
    inputs->addStretch();
    auto *bar = new QHBoxLayout;
    bar->setContentsMargins(14, 0, 10, 0);
    middle->addLayout(bar);
    title = heading("");
    bar->addWidget(title);
    bar->addStretch();
    labels = new QCheckBox("Подписи");
    labels->setChecked(true);
    bar->addWidget(labels);
    action(bar, "Раскладка", [this] {
        for (auto &n : doc.nodes)
            n.position.reset();
        canvas->display(doc);
        canvas->highlight(result);
        canvas->selected(-1, -1);
    })->setToolTip("Автоматически расположить вершины");
    action(bar, "Вписать", [this] { canvas->fit(); })->setToolTip("Показать граф целиком");
    canvas = new Canvas;
    middle->addWidget(canvas, 1);
    connect(labels, &QCheckBox::toggled, canvas, &Canvas::showLabels);
    counts = wrap();
    middle->addWidget(counts);
    auto *legend = wrap(timed ? "●  Обработчик     →  Вызов     🟥  Конфликт"
                              : "●  Вершина     →  Направление     ◆  Цвет группы     ━  Результат");
    middle->addWidget(legend);
    canvas->setToolTip("Колесо — масштаб. Потяните вершину или свободное место холста.");
    output->addWidget(heading(timed ? "АНАЛИЗ БЮДЖЕТОВ" : "АЛГОРИТМ"));
    algorithm = combo(timed ? QStringList{"Согласованность тайм-аутов"}
                            : QStringList{"BFS · поиск в ширину", "DFS · поиск в глубину", "Дейкстра", "Прим",
                                          "Компоненты связности", "Косарайю", "Кан", "Жадная раскраска",
                                          "Уэлш — Пауэлл"});
    output->addWidget(algorithm);
    start = new QComboBox;
    end = new QComboBox;
    auto *form = new QFormLayout;
    output->addLayout(form);
    form->addRow("Из вершины", start);
    form->addRow("В вершину", end);
    auto adjust = [=] {
        int a = algorithm->currentIndex();
        form->setRowVisible(start, !timed && a <= 2);
        form->setRowVisible(end, !timed && a == 2);
    };
    adjust();
    connect(algorithm, &QComboBox::currentIndexChanged, this, [=] {
        adjust();
        result = {};
        canvas->highlight(result);
        summary->clear();
        model->setResult({});
    });
    action(output, timed ? "▶   Проверить бюджеты" : "▶   Запустить алгоритм", [this] {
        run();
    })->setObjectName("primary");
    output->addSpacing(10);
    output->addWidget(heading("РЕЗУЛЬТАТ"));
    summary = wrap();
    output->addWidget(summary);
    table = new QTableView;
    model = new Rows(table);
    table->setModel(model);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->verticalHeader()->hide();
    table->setAlternatingRowColors(true);
    output->addWidget(table, 1);
    output->addWidget(heading("ИНСПЕКТОР"));
    info = wrap();
    output->addWidget(info);
    auto *picks = new QHBoxLayout;
    output->addLayout(picks);
    auto *pickStart = action(picks, "Начало пути", [this] { start->setCurrentIndex(canvas->vertex); });
    auto *pickEnd = action(picks, "Конец пути", [this] { end->setCurrentIndex(canvas->vertex); });
    auto updatePicks = [=] {
        bool visible = !timed && canvas->vertex >= 0;
        pickStart->setVisible(visible && algorithm->currentIndex() <= 2);
        pickEnd->setVisible(visible && algorithm->currentIndex() == 2);
    };
    updatePicks();
    connect(algorithm, &QComboBox::currentIndexChanged, this, updatePicks);
    canvas->selected = [this, updatePicks](int v, int e) {
        inspect(v, e);
        updatePicks();
    };
    connect(table->selectionModel(), &QItemSelectionModel::currentRowChanged, this,
            [this](const QModelIndex &index, const QModelIndex &) {
                int row = index.row();
                if (timed && row >= 0 && row < result.conflicts.size()) {
                    canvas->highlight(result, row);
                    inspect(-1, result.conflicts[row].outgoing);
                    info->setText(info->text() +
                                  QString("\nДопуск %1 мс · превышение %2 мс\nОграничение: %3")
                                      .arg(result.rows[row][2], result.rows[row][0], result.rows[row][4]));
                }
            });
    connect(start, &QComboBox::currentIndexChanged, this, [this] {
        if (!result.title.isEmpty()) {
            result = {};
            canvas->highlight(result);
            summary->setText("Готов к запуску");
            model->setResult({});
        }
    });
    connect(end, &QComboBox::currentIndexChanged, this, [this] {
        if (!result.title.isEmpty()) {
            result = {};
            canvas->highlight(result);
            summary->setText("Готов к запуску");
            model->setResult({});
        }
    });
    loadExample();
    run();
    QTimer::singleShot(0, canvas, &Canvas::fit);
}
void Workspace::showExample(int index) {
    examples->setCurrentIndex(index);
    loadExample();
    run();
}
void Workspace::loadExample() {
    doc = Document::load(examples->currentData().toString(), timed);
    refresh();
}
void Workspace::refresh() {
    result = {};
    canvas->display(doc);
    start->clear();
    end->clear();
    for (auto &v : doc.nodes) {
        QString name = QString("%1 · %2").arg(v.name).arg(v.id);
        start->addItem(name);
        end->addItem(name);
    }
    end->setCurrentIndex(end->count() - 1);
    storage->setCurrentIndex(doc.array ? 0 : 1);
    direction->setCurrentIndex(doc.directed ? 0 : 1);
    title->setText(doc.title);
    description->setText(doc.description);
    counts->setText(
        QString("   %1 вершин   /   %2 рёбер   ·   %3   ·   %4")
            .arg(doc.nodes.size())
            .arg(doc.edges.size())
            .arg(doc.array ? "массив" : "список", doc.directed ? "ориентированный" : "неориентированный"));
    summary->setText("Готов к запуску");
    model->setResult({});
    labels->setChecked(doc.edges.size() <= 60);
    canvas->selected(-1, -1);
}
void Workspace::inspect(int v, int i) {
    if (v >= 0) {
        const auto &n = doc.nodes[v];
        info->setText(QString("%1 · ID %2").arg(n.name).arg(n.id) +
                      (timed ? QString("\nВнешний бюджет: %1")
                                   .arg(n.budget ? QString::number(n.budget) + " мс" : "не задан")
                             : "\nДанные: " + n.data));
        return;
    }
    if (i >= 0) {
        const auto &e = doc.edges[i];
        info->setText(doc.edgeName(i) +
                      (timed ? QString("\nПопытка %1 мс · ретраи %2\nЗадержка %3 мс · полный бюджет %4 мс")
                                   .arg(e.timeout)
                                   .arg(e.retries)
                                   .arg(e.delay)
                                   .arg(e.total())
                             : QString("\nВес: %1").arg(e.weight)));
        return;
    }
    info->setText("Выберите вершину или ребро на холсте.");
}
void Workspace::edit(bool isEdge, bool existing) {
    int i = isEdge ? canvas->edge : canvas->vertex;
    if (existing && i < 0)
        throw std::runtime_error("Выберите объект на графе");
    QDialog dlg(this);
    dlg.setWindowTitle(existing ? "Изменить объект" : "Новый объект");
    auto *f = new QFormLayout(&dlg);
    if (!isEdge) {
        Vertex v = existing ? doc.nodes[i] : Vertex{};
        auto *name = new QLineEdit(v.name);
        f->addRow("Название", name);
        QLineEdit *payload = nullptr;
        if (!timed) {
            payload = new QLineEdit(v.data);
            f->addRow("Данные", payload);
        }
        auto *budget = spin(v.budget);
        budget->setSpecialValueText("Не задан");
        if (timed)
            f->addRow("Внешний бюджет, мс", budget);
        else {
            budget->setParent(&dlg);
            budget->hide();
        }
        if (!acceptForm(dlg, f))
            return;
        v.name = name->text().trimmed();
        if (v.name.isEmpty())
            throw std::runtime_error("Введите название");
        if (payload)
            v.data = payload->text();
        v.budget = budget->value();
        if (existing)
            doc.nodes[i] = v;
        else {
            QSet<int> used;
            for (auto &n : doc.nodes)
                used.insert(n.id);
            while (used.contains(v.id))
                ++v.id;
            doc.nodes.append(v);
        }
    } else {
        if (doc.nodes.size() < 2)
            throw std::runtime_error("Добавьте хотя бы две вершины");
        Link e = existing ? doc.edges[i] : Link{};
        auto *from = new QComboBox;
        auto *to = new QComboBox;
        for (auto &n : doc.nodes) {
            QString s = QString("%1 · %2").arg(n.name).arg(n.id);
            from->addItem(s);
            to->addItem(s);
        }
        from->setCurrentIndex(existing ? e.from : std::max(0, canvas->vertex));
        to->setCurrentIndex(existing ? e.to : (from->currentIndex() + 1) % to->count());
        f->addRow("Откуда", from);
        f->addRow("Куда", to);
        auto *value = spin(timed ? e.timeout : e.weight, timed ? 1 : INT_MIN);
        f->addRow(timed ? "Попытка, мс" : "Вес", value);
        QSpinBox *retry = nullptr, *delay = nullptr;
        if (timed) {
            retry = spin(e.retries);
            delay = spin(e.delay);
            f->addRow("Ретраи", retry);
            f->addRow("Задержка, мс", delay);
        }
        if (!acceptForm(dlg, f))
            return;
        e.from = from->currentIndex();
        e.to = to->currentIndex();
        if (e.from == e.to)
            throw std::runtime_error("Петли запрещены");
        if (timed) {
            e.timeout = value->value();
            e.retries = retry->value();
            e.delay = delay->value();
        } else
            e.weight = value->value();
        if (existing)
            doc.edges[i] = e;
        else
            doc.edges.append(e);
    }
    refresh();
}
void Workspace::erase() {
    int v = canvas->vertex, e = canvas->edge;
    if (e >= 0)
        doc.edges.removeAt(e);
    else if (v >= 0) {
        doc.nodes.removeAt(v);
        for (int i = doc.edges.size() - 1; i >= 0; --i) {
            auto &l = doc.edges[i];
            if (l.from == v || l.to == v)
                doc.edges.removeAt(i);
            else {
                if (l.from > v)
                    --l.from;
                if (l.to > v)
                    --l.to;
            }
        }
    } else
        throw std::runtime_error("Выберите объект на графе");
    refresh();
}
void Workspace::generate() {
    QDialog dlg(this);
    dlg.setWindowTitle("Генерация графа");
    auto *f = new QFormLayout(&dlg);
    auto *topo = combo(
        timed ? QStringList{"Случайный", "Без конфликтов", "С конфликтами"}
              : QStringList{"Цепь", "Цикл", "Звезда", "Полный", "Дерево", "Случайный", "Случайный DAG"});
    auto *size = spin(12, 0, 120);
    auto *density = new QDoubleSpinBox;
    density->setRange(0, 1);
    density->setSingleStep(.05);
    density->setValue(.15);
    auto *seed = new QLineEdit("42");
    seed->setValidator(new QRegularExpressionValidator(QRegularExpression("[0-9]{1,10}"), seed));
    f->addRow("Топология", topo);
    f->addRow("Вершины", size);
    f->addRow("Плотность", density);
    f->addRow("Seed", seed);
    if (acceptForm(dlg, f)) {
        bool ok = false;
        unsigned value = seed->text().toUInt(&ok);
        if (!ok)
            throw std::runtime_error("Seed должен быть целым от 0 до 4294967295");
        auto work = [time = timed, directed = direction->currentIndex() == 0,
                     array = storage->currentIndex() == 0, kind = topo->currentIndex(), n = size->value(),
                     p = density->value(),
                     value] { return Document::generate(time, directed, array, kind, n, p, value); };
        doc = withProgress(this, "Построение графа…", size->value() > 50, work);
        refresh();
    }
}
void Workspace::run() {
    auto work = [snapshot = doc, compute = analyze, a = algorithm->currentIndex(),
                 first = start->currentIndex(),
                 last = end->currentIndex()] { return compute(snapshot, a, first, last); };
    result = withProgress(this, "Выполняется анализ графа…", doc.nodes.size() > 150 || doc.edges.size() > 400,
                          work);
    canvas->highlight(result);
    summary->setText(result.title);
    model->setResult(result);
    table->resizeColumnsToContents();
    table->horizontalHeader()->setStretchLastSection(true);
    if (timed && !result.rows.isEmpty())
        table->setCurrentIndex(model->index(0, 0));
}
