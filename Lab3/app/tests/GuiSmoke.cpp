#include "../Workspace.h"
#include "../BenchPage.h"
#include <QtTest/QTest>

namespace {
void check(bool ok, const char *message) {
    if (!ok)
        throw std::runtime_error(message);
}
QPushButton *button(QWidget &page, QString text) {
    for (auto *b : page.findChildren<QPushButton *>())
        if (b->text().contains(text))
            return b;
    throw std::runtime_error(("Нет кнопки " + text).toStdString());
}
QComboBox *choices(QWidget &page, QString text) {
    for (auto *box : page.findChildren<QComboBox *>())
        if (box->findText(text) >= 0)
            return box;
    throw std::runtime_error(("Нет списка " + text).toStdString());
}
bool hasText(QWidget &page, QString text) {
    for (auto *l : page.findChildren<QLabel *>())
        if (l->text().contains(text))
            return true;
    return false;
}
void chooseFile(QString path) {
    QTimer::singleShot(0, [path] {
        auto *dialog = qobject_cast<QFileDialog *>(QApplication::activeModalWidget());
        dialog->selectFile(path);
        QMetaObject::invokeMethod(dialog, "accept", Qt::QueuedConnection);
    });
}
void renderGraph(bool timed) {
    std::unique_ptr<Workspace> owner(timed ? static_cast<Workspace *>(new TimeoutWorkspace)
                                           : new GraphWorkspace);
    Workspace &page = *owner;
    page.resize(1200, 720);
    page.show();
    QApplication::processEvents();
    auto *list = choices(page, timed ? "Контрольный каскад" : "Транспортная сеть");
    auto *view = page.findChild<QGraphicsView *>();
    auto *table = page.findChild<QTableView *>();
    auto *labels = page.findChild<QCheckBox *>();
    check(labels, "edge labels control");
    list->setCurrentIndex(2);
    button(page, "Открыть пример")->click();
    check(!labels->isChecked(), "hide edge labels on a large graph");
    list->setCurrentIndex(0);
    button(page, "Открыть пример")->click();
    check(labels->isChecked(), "restore edge labels on a small graph");

    for (int i = 0; i < list->count(); ++i) {
        list->setCurrentIndex(i);
        button(page, "Открыть пример")->click();
        auto doc = Document::load(list->currentData().toString(), timed);
        if (timed) {
            button(page, "Проверить бюджеты")->click();
            if (i == 0) {
                check(table->model()->rowCount() == 2 &&
                          table->model()->index(0, 0).data().toString() == "150" &&
                          table->model()->index(1, 0).data().toString() == "20",
                      "design result");
                table->setCurrentIndex(table->model()->index(1, 0));
                check(hasText(page, "превышение 20 мс"), "conflict selection");
            }
        } else {
            auto *algo = choices(page, "Дейкстра");
            for (int a = 0; a < algo->count(); ++a) {
                if ((a == 3 && doc.directed) || (a == 6 && i != 3))
                    continue;
                algo->setCurrentIndex(a);
                button(page, "Запустить алгоритм")->click();
                check(table->model()->rowCount() > 0, "algorithm result");
            }
        }
        QTemporaryDir tmp;
        auto path = tmp.filePath("copy.json");
        doc.save(path);
        auto copy = Document::load(path, timed);
        check(copy.nodes.size() == doc.nodes.size() && copy.edges.size() == doc.edges.size() &&
                  copy.nodes.last().position == doc.nodes.last().position,
              "round trip");
        if (i == 0) {
            auto viaGui = tmp.filePath("gui.json");
            chooseFile(viaGui);
            button(page, "Сохранить")->click();
            auto saved = Document::load(viaGui, timed);
            check(saved.edges.size() == doc.edges.size(), "save dialog");
            chooseFile(viaGui);
            button(page, "Загрузить")->click();
            QFile bad(tmp.filePath("bad.json"));
            check(bad.open(QIODevice::WriteOnly), "temporary file");
            bad.write("{}");
            bad.close();
            bool rejected = false;
            QTimer waiter;
            QObject::connect(&waiter, &QTimer::timeout, [&] {
                if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
                    rejected = true;
                    box->accept();
                }
            });
            waiter.start(10);
            chooseFile(bad.fileName());
            button(page, "Загрузить")->click();
            waiter.stop();
            check(rejected && hasText(page, doc.title), "invalid load preserved document");
            auto curves = view->scene()->items();
            QVector<QPainterPath> pair;
            for (auto *item : curves)
                if (auto *pathItem = dynamic_cast<QGraphicsPathItem *>(item)) {
                    if (item->toolTip().startsWith("Порт — Вокзал"))
                        pair.append(pathItem->path());
                }
            if (!timed)
                check(pair.size() == 2 && pair[0] != pair[1], "parallel geometry");
            int scroll = view->horizontalScrollBar()->value();
            auto *viewport = view->viewport();
            QTest::mousePress(viewport, Qt::LeftButton, {}, QPoint(18, 18));
            QTest::mouseMove(viewport, QPoint(68, 32));
            QTest::mouseRelease(viewport, Qt::LeftButton, {}, QPoint(68, 32));
            check(view->horizontalScrollBar()->value() != scroll, "pan");
        }
        auto before = view->transform().m11();
        QPointF pos(200, 200);
        QWheelEvent zoom(pos, view->mapToGlobal(pos.toPoint()), {}, QPoint(0, 120), Qt::NoButton,
                         Qt::NoModifier, Qt::NoScrollPhase, false);
        QApplication::sendEvent(view->viewport(), &zoom);
        check(view->transform().m11() > before, "zoom");
        button(page, "Вписать")->click();
    }
    for (int t = 0; t < (timed ? 3 : 7); ++t) {
        QTimer::singleShot(0, [t] {
            auto *d = qobject_cast<QDialog *>(QApplication::activeModalWidget());
            d->findChild<QComboBox *>()->setCurrentIndex(t);
            d->accept();
        });
        button(page, "Сгенерировать")->click();
        check(table->model()->rowCount() == 0, "generation invalidation");
    }
    QTimer::singleShot(0, [] {
        auto *d = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        d->findChild<QLineEdit *>()->setText("Дубликат");
        d->accept();
    });
    button(page, timed ? "+  Обработчик" : "+  Вершина")->click();
    QGraphicsItem *node = nullptr;
    for (auto *item : view->scene()->items())
        if (item->toolTip() == "Дубликат") {
            node = item;
            break;
        }
    check(node, "add node");
    node->setSelected(true);
    auto original = node->pos();
    node->setPos(original + QPointF(50, 70));
    check(node->pos() != original, "move node");
    QTimer::singleShot(0, [] {
        auto *d = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        d->findChild<QLineEdit *>()->setText("Изменён");
        d->accept();
    });
    button(page, "Изменить выбранное")->click();
    for (auto *item : view->scene()->items())
        if (item->toolTip() == "Изменён")
            item->setSelected(true);
    button(page, "Удалить выбранное")->click();
    for (auto *item : view->scene()->items())
        check(item->toolTip() != "Изменён", "delete");
    list->setCurrentIndex(0);
    button(page, "Открыть пример")->click();
    auto createOrEdit = [&](QString label, int value) {
        QTimer::singleShot(0, [value] {
            auto *d = qobject_cast<QDialog *>(QApplication::activeModalWidget());
            d->findChild<QSpinBox *>()->setValue(value);
            d->accept();
        });
        button(page, label)->click();
    };
    createOrEdit(timed ? "+  Вызов" : "+  Ребро", 23);
    auto selectLast = [&] {
        int index = timed ? 5 : 13;
        for (auto *item : view->scene()->items())
            if (item->toolTip().endsWith("#" + QString::number(index))) {
                item->setSelected(true);
                return true;
            }
        return false;
    };
    check(selectLast(), "add edge");
    createOrEdit("Изменить выбранное", 37);
    check(selectLast(), "edit edge");
    check(hasText(page, timed ? "Попытка 37 мс" : "Вес: 37"), "edge payload");
    button(page, "Удалить выбранное")->click();
    check(!selectLast(), "delete edge");
    if (timed) {
        // Замыкаем каскад D -> A. Анализатор должен вернуть ошибку через диалог.
        QTimer::singleShot(0, [] {
            auto *d = qobject_cast<QDialog *>(QApplication::activeModalWidget());
            auto boxes = d->findChildren<QComboBox *>();
            boxes[0]->setCurrentIndex(3);
            boxes[1]->setCurrentIndex(0);
            d->accept();
        });
        button(page, "+  Вызов")->click();
        bool caught = false;
        QTimer::singleShot(0, [&] {
            if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
                caught = box->text().contains("цикл");
                box->accept();
            }
        });
        button(page, "Проверить бюджеты")->click();
        check(caught, "cycle error");
    }
}
void bench() {
    BenchPage page;
    page.show();
    auto *list = choices(page, "Память");
    auto *preset = choices(page, "Расширенный");
    auto *table = page.findChild<QTableWidget *>();
    auto *exportCsv = button(page, "Экспорт CSV");
    auto checkEmptyReport = [&] {
        check(table->rowCount() == 0 && table->columnCount() == 0 && !exportCsv->isEnabled(),
              "report must be empty until an experiment runs");
    };
    checkEmptyReport();
    const bool extended = QApplication::arguments().contains("--extended");
    preset->setCurrentIndex(extended ? 1 : 0);
    for (int k = 0; k < 5; ++k) {
        list->setCurrentIndex(k);
        checkEmptyReport();
        button(page, "▶")->click();
        auto *run = button(page, "▶");
        QElapsedTimer timer;
        timer.start();
        while (!run->isEnabled() && timer.elapsed() < 180000)
            QTest::qWait(10);
        check(hasText(page, "Новый запуск · завершён"), "benchmark failed");
        check(table->rowCount() > 0 && exportCsv->isEnabled(), "empty report");
        auto *metric = choices(page, k == 3 ? "Выделено, КиБ" : "Время, мкс");
        if (metric->count() > 1)
            metric->setCurrentIndex(1);
        QTemporaryDir tmp;
        auto file = tmp.filePath("report.csv");
        chooseFile(file);
        exportCsv->click();
        QFile csv(file);
        check(csv.open(QIODevice::ReadOnly), "export file");
        auto bytes = csv.readAll();
        check(bytes.startsWith("topology,storage,operation,vertices,edges") &&
                  bytes.count('\n') == table->rowCount() + 1,
              "export rows");
    }
    preset->setCurrentIndex(extended ? 0 : 1);
    checkEmptyReport();
    preset->setCurrentIndex(extended ? 1 : 0);
    button(page, "▶")->click();
    button(page, "Остановить")->click();
    QElapsedTimer timer;
    timer.start();
    while (!button(page, "▶")->isEnabled() && timer.elapsed() < 5000)
        QTest::qWait(10);
    check(hasText(page, "Новый запуск · остановлен"), "cancel");
    button(page, "▶")->click(); // Проверяем завершение потока при закрытии.
}
} // namespace
int main(int argc, char **argv) {
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QApplication app(argc, argv);
    try {
        renderGraph(true);
        renderGraph(false);
        bench();
    } catch (const std::exception &e) {
        qCritical("%s", e.what());
        return 1;
    }
    return 0;
}
