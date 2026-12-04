#include "BenchPage.h"
#include "../benchmarks/Benchmarks.h"
#include <sstream>
#include <cmath>
using namespace lab3_benchmarks;

namespace {
const QStringList files = {"storage", "coloring", "density", "memory", "timeouts"};
const QStringList descriptions = {
    "Сравнение времени операций массива и списка при росте графа.",
    "Скорость раскраски и число использованных цветов на одних и тех же графах.",
    "Стоимость обхода и раскраски при увеличении числа рёбер.",
    "Выделенная и удержанная память при построении и удалении элементов.",
    "Время проверки при разном числе проверяемых пар P и конфликтов K."};
struct Plot : QWidget {
    QMap<QString, QVector<QPointF>> series;
    QString xName, yName;
    bool lines = true;
    Plot() { setMinimumHeight(205); }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), QColor("#111c28"));
        QRectF a(75, 35, width() - 100, height() - 96);
        if (a.width() < 10 || a.height() < 10)
            return;
        double xmax = 1, ymax = 1;
        for (const auto &points : series)
            for (auto pt : points) {
                xmax = std::max(pt.x(), xmax);
                ymax = std::max(pt.y(), ymax);
            }
        p.setPen(QColor("#b9cadb"));
        p.drawText(12, 20, yName);
        p.drawText(QRectF(a.left(), a.bottom() + 18, a.width(), 20), Qt::AlignRight, xName);
        for (int i = 0; i <= 4; ++i) {
            double t = i / 4., x = a.left() + t * a.width(), y = a.bottom() - t * a.height();
            p.setPen(QColor("#293849"));
            p.drawLine(QPointF(a.left(), y), QPointF(a.right(), y));
            p.setPen(QColor("#adbdce"));
            p.drawText(QRectF(0, y - 10, 68, 20), Qt::AlignRight | Qt::AlignVCenter,
                       QString::number(ymax * t, 'g', 3));
            p.drawText(QRectF(x - 27, a.bottom() + 2, 54, 17), Qt::AlignCenter,
                       QString::number(xmax * t, 'g', 3));
        }
        int k = 0, lx = 12;
        for (auto it = series.begin(); it != series.end(); ++it) {
            QColor c = QColor::fromHsv((203 + k++ * 137) % 360, 145, 240);
            p.setPen(QPen(c, 2));
            p.setBrush(c);
            QPointF prev;
            bool first = true;
            for (auto raw : it.value()) {
                QPointF pt(a.left() + raw.x() / xmax * a.width(), a.bottom() - raw.y() / ymax * a.height());
                if (lines && !first)
                    p.drawLine(prev, pt);
                p.drawEllipse(pt, 3.5, 3.5);
                prev = pt;
                first = false;
            }
            p.drawText(lx, height() - 8, it.key());
            lx += p.fontMetrics().horizontalAdvance(it.key()) + 18;
        }
    }
};
template <class T> QString join(const std::vector<T> &values) {
    QStringList s;
    for (auto v : values)
        s << QString::number(v);
    return s.join(", ");
}
template <class T> std::vector<T> parse(QString text) {
    std::vector<T> values;
    for (QString s : text.split(',')) {
        bool ok = false;
        T value;
        if constexpr (std::is_same_v<T, double>)
            value = s.trimmed().toDouble(&ok);
        else if constexpr (std::is_unsigned_v<T>)
            value = s.trimmed().toUInt(&ok);
        else
            value = s.trimmed().toInt(&ok);
        if (!ok)
            throw std::runtime_error("Проверьте числовые параметры");
        values.push_back(value);
    }
    return values;
}
using Settings = QMap<QString, QString>;
Report measure(int kind, Preset preset, const Settings &s, const Control &control, const MemoryProbe &probe) {
    auto integer = [&](QString key) {
        bool ok = false;
        int value = s.value(key).toInt(&ok);
        if (!ok)
            throw std::runtime_error("Ожидается одно целое число");
        return value;
    };
    unsigned seed = 0;
    if (s.contains("Seed")) {
        bool ok = false;
        seed = s["Seed"].toUInt(&ok);
        if (!ok)
            throw std::runtime_error("Некорректный seed");
    }
    Sampling sampling;
    if (kind != 3)
        sampling = {integer("Повторы"), integer("Прогрев")};
    if (kind == 0) {
        auto v = StorageDefaults(preset);
        v.seed = seed;
        v.sizes = parse<int>(s["Размеры"]);
        v.edgesPerVertex = integer("Рёбер на вершину");
        v.sampling = sampling;
        return RunStorage(v, probe, control);
    }
    if (kind == 1) {
        auto v = ColoringDefaults(preset);
        v.linearSize = integer("Цепь");
        v.completeSize = integer("Полный");
        v.randomSize = integer("Случайный");
        v.probabilities = parse<double>(s["Плотности"]);
        v.seeds = parse<unsigned>(s["Seeds"]);
        v.sampling = sampling;
        return RunColoring(v, control);
    }
    if (kind == 2) {
        auto v = DensityDefaults(preset);
        v.seed = seed;
        v.vertices = integer("Вершины");
        v.probabilities = parse<double>(s["Плотности"]);
        v.sampling = sampling;
        return RunDensity(v, control);
    }
    if (kind == 3)
        return RunMemory({integer("Кратные рёбра"), integer("Вершины"), integer("Контрольные точки")}, probe,
                         control);
    auto v = TimeoutDefaults(preset);
    v.seed = seed;
    v.hubSizes = parse<int>(s["Размеры узла"]);
    v.dagSizes = parse<int>(s["Размеры DAG"]);
    v.probabilities = parse<double>(s["Плотности"]);
    v.sampling = sampling;
    return RunTimeouts(v, control);
}
} // namespace
BenchPage::BenchPage() {
    auto *layout = new QHBoxLayout(this);
    auto *side = new QVBoxLayout;
    layout->addLayout(side);
    auto *body = new QVBoxLayout;
    layout->addLayout(body, 1);
    auto *caption = new QLabel("ЭКСПЕРИМЕНТ");
    caption->setObjectName("section");
    side->addWidget(caption);
    experiment = new QComboBox;
    experiment->addItems({"Массив и список", "Раскраски", "Плотность", "Память", "Тайм-ауты"});
    side->addWidget(experiment);
    description = new QLabel;
    description->setWordWrap(true);
    description->setFixedWidth(208);
    side->addWidget(description);
    preset = new QComboBox;
    preset->addItems({"Быстрый", "Расширенный"});
    side->addWidget(preset);
    auto button = [&](QString s, auto action) {
        auto *b = new QPushButton(s);
        side->addWidget(b);
        connect(b, &QPushButton::clicked, this, action);
        return b;
    };
    options = button("Настройки…", &BenchPage::configure);
    go = button("▶   Запустить", &BenchPage::launch);
    go->setObjectName("primary");
    cancel = button("Остановить", [this] {
        stopping = true;
        progress->setText("Остановка после операции…");
    });
    cancel->setEnabled(false);
    progress = new QLabel;
    progress->setWordWrap(true);
    progress->setFixedWidth(208);
    side->addWidget(progress);
    progressBar = new QProgressBar;
    progressBar->hide();
    side->addWidget(progressBar);
    side->addStretch();
    archive = button("Открыть архив", &BenchPage::loadArchive);
    button("Экспорт CSV", [this] {
        QString path = QFileDialog::getSaveFileName(
            this, "Экспорт", files[experiment->currentIndex()] + ".csv", "CSV (*.csv)");
        if (path.isEmpty())
            return;
        QSaveFile f(path);
        if (!f.open(QIODevice::WriteOnly) || f.write(csv) != csv.size() || !f.commit())
            QMessageBox::warning(this, "CSV", "Ошибка записи");
    });
    auto *bar = new QHBoxLayout;
    body->addLayout(bar);
    source = new QLabel;
    source->setObjectName("section");
    bar->addWidget(source);
    bar->addStretch();
    filter = new QComboBox;
    metric = new QComboBox;
    bar->addWidget(filter);
    bar->addWidget(metric);
    auto *split = new QSplitter(Qt::Vertical);
    body->addWidget(split);
    plot = new Plot;
    split->addWidget(plot);
    table = new QTableWidget;
    split->addWidget(table);
    split->setSizes({340, 260});
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->verticalHeader()->hide();
    for (auto *c : {experiment, preset})
        connect(c, &QComboBox::currentIndexChanged, this, [this] {
            defaults();
            loadArchive();
        });
    for (auto *c : {filter, metric})
        connect(c, &QComboBox::currentIndexChanged, this, [this] { chart(); });
    defaults();
    loadArchive();
}
void BenchPage::defaults() {
    settings.clear();
    int k = experiment->currentIndex();
    auto p = Preset(preset->currentIndex());
    description->setText(descriptions[k]);
    if (k != 3) {
        settings["Повторы"] = "15";
        settings["Прогрев"] = "3";
    }
    if (k == 0) {
        auto v = StorageDefaults(p);
        settings["Seed"] = QString::number(v.seed);
        settings["Размеры"] = join(v.sizes);
        settings["Рёбер на вершину"] = QString::number(v.edgesPerVertex);
    }
    if (k == 1) {
        auto v = ColoringDefaults(p);
        settings["Цепь"] = QString::number(v.linearSize);
        settings["Полный"] = QString::number(v.completeSize);
        settings["Случайный"] = QString::number(v.randomSize);
        settings["Плотности"] = join(v.probabilities);
        settings["Seeds"] = join(v.seeds);
    }
    if (k == 2) {
        auto v = DensityDefaults(p);
        settings["Seed"] = QString::number(v.seed);
        settings["Вершины"] = QString::number(v.vertices);
        settings["Плотности"] = join(v.probabilities);
    }
    if (k == 3) {
        auto v = MemoryDefaults(p);
        settings["Кратные рёбра"] = QString::number(v.parallelEdges);
        settings["Вершины"] = QString::number(v.vertices);
        settings["Контрольные точки"] = QString::number(v.checkpoints);
    }
    if (k == 4) {
        auto v = TimeoutDefaults(p);
        settings["Seed"] = QString::number(v.seed);
        settings["Размеры узла"] = join(v.hubSizes);
        settings["Размеры DAG"] = join(v.dagSizes);
        settings["Плотности"] = join(v.probabilities);
    }
}
void BenchPage::configure() {
    QDialog d(this);
    d.setWindowTitle("Параметры эксперимента");
    QFormLayout f(&d);
    QMap<QString, QLineEdit *> edits;
    for (auto it = settings.begin(); it != settings.end(); ++it) {
        auto *e = new QLineEdit(it.value());
        f.addRow(it.key(), e);
        edits[it.key()] = e;
    }
    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    f.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::accepted, &d, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    if (d.exec())
        for (auto it = edits.begin(); it != edits.end(); ++it)
            settings[it.key()] = it.value()->text();
}
void BenchPage::loadArchive() {
    QFile f(":/benchmarks/results/" + QString(preset->currentIndex() ? "extended" : "quick") + "/" +
            files[experiment->currentIndex()] + ".csv");
    if (f.open(QIODevice::ReadOnly))
        display(f.readAll(), "Архив · " + preset->currentText());
}
void BenchPage::display(QByteArray data, QString name) {
    csv = data;
    source->setText(name);
    QSignalBlocker b(filter), m(metric);
    filter->clear();
    metric->clear();
    auto lines = QString::fromUtf8(csv).trimmed().split('\n');
    auto headers = lines.takeFirst().split(',');
    table->clear();
    table->setColumnCount(headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->setRowCount(lines.size());
    int k = experiment->currentIndex();
    if (k == 4)
        filter->addItem("Все размеры");
    for (int i = 0; i < lines.size(); ++i) {
        auto cells = lines[i].split(',');
        for (int j = 0; j < cells.size(); ++j)
            table->setItem(i, j, new QTableWidgetItem(cells[j]));
        QString key = cells[k == 0 ? 2 : 0];
        if (k == 4)
            key = QString("V=%1 · E=%2").arg(cells[3], cells[4]);
        if ((k != 0 || key != "memory") && filter->findText(key) < 0)
            filter->addItem(key);
    }
    if (k != 3)
        metric->addItem("Время, мкс", "median_ns");
    if (k == 1)
        metric->addItem("Количество цветов", "colors");
    if (k == 3) {
        metric->addItem("Выделено, КиБ", "live_bytes");
        metric->addItem("Пик, КиБ", "peak_bytes");
    }
    if (k == 4)
        metric->addItem("Время по K, мкс", "conflicts");
    table->resizeColumnsToContents();
    chart();
}
void BenchPage::chart() {
    auto *p = static_cast<Plot *>(plot);
    p->series.clear();
    int k = experiment->currentIndex();
    auto key = metric->currentData().toString();
    QString x = QStringList{"vertices", "edges", "edges", "checkpoint",
                            key == "conflicts" ? "conflicts" : "pairs"}[k],
            y = key == "conflicts" ? "median_ns" : key;
    p->xName = QStringList{"Число вершин", "Число рёбер", "Фактическое число рёбер", "Контрольная точка",
                           key == "conflicts" ? "Конфликты K" : "Проверяемые пары P"}[k];
    p->yName = metric->currentText();
    p->lines = k != 1 && k != 4;
    QHash<QString, int> cols;
    for (int j = 0; j < table->columnCount(); ++j)
        cols[table->horizontalHeaderItem(j)->text()] = j;
    for (int i = 0; i < table->rowCount(); ++i) {
        auto cell = [&](QString col) { return table->item(i, cols.value(col))->text(); };
        auto group = k == 0 ? cell("operation") : cell("topology");
        if (k == 4)
            group = QString("V=%1 · E=%2").arg(cell("vertices"), cell("edges"));
        if ((group != filter->currentText() && filter->currentText() != "Все размеры") || cell(y).isEmpty())
            continue;
        auto series = (k == 0 || k == 3) ? cell("storage") : cell("operation");
        if (k == 4)
            series = cell("topology") + " / " + series;
        p->series[series].append({cell(x).toDouble(), cell(y).toDouble() / (y == "median_ns" ? 1000.
                                                                            : k == 3         ? 1024.
                                                                                             : 1.)});
    }
    for (auto &points : p->series)
        std::stable_sort(points.begin(), points.end(), [](auto a, auto b) { return a.x() < b.x(); });
    p->update();
}
void BenchPage::launch() {
    if (worker)
        return;
    int k = experiment->currentIndex();
    auto p = Preset(preset->currentIndex());
    auto config = settings;
    stopping = false;
    for (QWidget *w : QList<QWidget *>{experiment, preset, options, go, archive})
        w->setEnabled(false);
    cancel->setEnabled(true);
    progressBar->setRange(0, 0);
    progressBar->show();
    progress->setText("Подготовка…");
    worker = QThread::create([this, k, p, config] {
        try {
            Control control;
            control.cancel = [this] { return stopping.load(); };
            control.progress = [this](const Row &r, int i, int n) {
                QString msg = QString("%1 · %2/%3").arg(QString::fromStdString(r.operation)).arg(i).arg(n);
                QMetaObject::invokeMethod(
                    this,
                    [this, msg, i, n] {
                        progress->setText(msg);
                        progressBar->setRange(0, n);
                        progressBar->setValue(i);
                    },
                    Qt::QueuedConnection);
            };
            MemoryProbe probe = [](const MemoryRequest &request, const auto &consume) {
                QProcess child;
                QStringList args;
                for (auto &s : MemoryArguments(request))
                    args << QString::fromStdString(s);
                child.start(QCoreApplication::applicationDirPath() + "/lab3_memory_probe", args);
                if (!child.waitForStarted())
                    throw std::runtime_error("Не удалось запустить lab3_memory_probe");
                while (child.state() != QProcess::NotRunning || child.canReadLine()) {
                    while (child.canReadLine()) {
                        std::istringstream line(child.readLine().toStdString());
                        if (!consume(ReadMemorySample(line))) {
                            child.kill();
                            child.waitForFinished();
                            return;
                        }
                    }
                    if (child.state() != QProcess::NotRunning)
                        child.waitForReadyRead(50);
                }
                if (child.exitCode() != 0 || child.exitStatus() != QProcess::NormalExit)
                    throw std::runtime_error("Ошибка процесса измерения памяти");
            };
            auto report = measure(k, p, config, control, probe);
            std::ostringstream out;
            WriteCsv(out, report);
            auto data = QByteArray::fromStdString(out.str());
            bool stopped = report.cancelled;
            QMetaObject::invokeMethod(
                this,
                [this, data, stopped] {
                    display(data, stopped ? "Новый запуск · остановлен" : "Новый запуск · завершён");
                    progress->setText(stopped ? "Остановлено" : "Готово");
                },
                Qt::QueuedConnection);
        } catch (const std::exception &e) {
            QString msg = QString::fromUtf8(e.what());
            QMetaObject::invokeMethod(this, [this, msg] { progress->setText(msg); }, Qt::QueuedConnection);
        }
    });
    connect(worker, &QThread::finished, this, [this] {
        worker->wait();
        delete worker;
        worker = nullptr;
        cancel->setEnabled(false);
        progressBar->hide();
        for (QWidget *w : QList<QWidget *>{experiment, preset, options, go, archive})
            w->setEnabled(true);
    });
    worker->start();
}
BenchPage::~BenchPage() {
    stopping = true;
    if (worker) {
        worker->wait();
        delete worker;
    }
}
