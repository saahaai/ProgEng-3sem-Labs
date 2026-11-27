#include "Test.h"
#include "BookTab.h"
#include "MainWindow.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QElapsedTimer>
#include <QFile>
#include <QFileDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTableView>
#include <QTableWidget>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QThread>
#include <QTimer>

#include <vector>

namespace {

template <class Widget>
Widget& Find(QWidget& parent, const char* name) {
    auto* widget = parent.findChild<Widget*>(name);
    CHECK(widget != nullptr);
    return *widget;
}

template <class Ready>
void Wait(Ready ready) {
    QElapsedTimer timer;
    timer.start();
    while (!ready() && timer.elapsed() < 10000) {
        QApplication::processEvents();
        QThread::msleep(1);
    }
    CHECK(ready());
}

void Click(QWidget& window, const char* name) {
    auto& button = Find<QPushButton>(window, name);
    CHECK(button.isEnabled());
    button.click();
}

void SetNumber(QWidget& window, const char* name, int value) {
    Find<QSpinBox>(window, name).setValue(value);
}

QString Status(QWidget& window, const char* name) { return Find<QLabel>(window, name).text(); }

void PickFile(QWidget& window, const char* action, const QString& path, const QString& filter = {}) {
    bool submitted = false;
    QTimer timer;
    QObject::connect(&timer, &QTimer::timeout, &window, [&] {
        auto* dialog = qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
        if (!dialog) return;
        timer.stop();
        if (!filter.isEmpty()) dialog->selectNameFilter(filter);
        auto* name = dialog->findChild<QLineEdit*>("fileNameEdit");
        if (name) name->setText(path);
        static_cast<QDialog*>(dialog)->accept();
        submitted = !dialog->isVisible();
        if (!submitted) dialog->reject();
    });
    timer.start(10);
    Click(window, action);
    if (!submitted) throw std::runtime_error(std::string(action) + ": " + path.toStdString());
}

QByteArray Contents(const QString& path) {
    QFile input(path);
    CHECK(input.open(QIODevice::ReadOnly));
    return input.readAll();
}

}

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    app.setAttribute(Qt::AA_DontUseNativeDialogs);
    app.setQuitOnLastWindowClosed(false);
    return Run({
        {"Демо, страницы, поиск, смена структуры и переход", [] {
            MainWindow window;
            window.show();
            auto& tabs = Find<QTabWidget>(window, "mainTabs");
            auto& index = Find<QTableView>(window, "indexTable");
            auto& page = Find<QSpinBox>(window, "pageNumber");
            auto& query = Find<QLineEdit>(window, "query");
            Click(window, "demoText");
            Wait([&] { return Find<QPushButton>(window, "buildBook").isEnabled(); });
            Click(window, "buildBook");
            Wait([&] { return index.model()->rowCount() > 0; });
            CHECK(Status(window, "indexAgreement").contains("совпадают"));
            CHECK(Find<QPlainTextEdit>(window, "pageText").toPlainText().startsWith("1  │  Ель"));
            Click(window, "nextPage");
            CHECK(page.value() == 2);
            Click(window, "previousPage");
            CHECK(page.value() == 1);
            page.setValue(page.maximum());
            CHECK(page.value() > 2);
            tabs.setCurrentIndex(1);
            int fullCount = index.model()->rowCount();
            query.setText(" «ЁЖ!» ");
            Click(window, "searchWord");
            CHECK(index.model()->rowCount() == 1);
            CHECK(index.model()->index(0, 0).data().toString() == "ёж");
            Find<QComboBox>(window, "indexStructure").setCurrentIndex(1);
            CHECK(index.model()->index(0, 0).data().toString() == "ёж");
            Find<QCheckBox>(window, "details").setChecked(true);
            CHECK(index.model()->index(0, 1).data().toString().contains("(1, 1)"));
            auto& pages = Find<QComboBox>(window, "wordPage");
            pages.setCurrentIndex(pages.count() - 1);
            int destination = pages.currentData().toInt();
            Click(window, "goToWordPage");
            CHECK(tabs.currentIndex() == 0 && page.value() == destination);
            tabs.setCurrentIndex(1);
            query.setText("отсутствующее-слово");
            Click(window, "searchWord");
            CHECK(index.model()->rowCount() == 0 && Status(window, "indexStatus").contains("отсутствует"));
            Click(window, "showAll");
            CHECK(index.model()->rowCount() == fullCount);
        }},
        {"КМП на обеих структурах, координаты и сброс поиска", [] {
            MainWindow window;
            window.show();
            Find<QPlainTextEdit>(window, "sourceText").setPlainText(
                "СУПЕР-ЁЖ СУПЕР-ЁЖ Mini-ЁЖ BETA42 beta43 extra");
            SetNumber(window, "pageSize", 32);
            SetNumber(window, "lineSize", 15);
            Click(window, "buildBook");
            Wait([&] { return Status(window, "indexAgreement").contains("совпадают"); });
            auto& tabs = Find<QTabWidget>(window, "mainTabs");
            tabs.setCurrentIndex(1);
            auto& table = Find<QTableView>(window, "indexTable");
            auto& structure = Find<QComboBox>(window, "indexStructure");
            auto& mode = Find<QComboBox>(window, "indexSearchMode");
            auto& query = Find<QLineEdit>(window, "query");
            const int fullCount = table.model()->rowCount();
            CHECK(fullCount == 5);
            CHECK(mode.currentText() == "Точный поиск");
            mode.setCurrentIndex(1);
            CHECK(mode.currentText() == "Поиск подстроки (КМП)");

            using Result = std::vector<std::pair<QString, QString>>;
            const auto results = [&] {
                Result rows;
                for (int i = 0; i < table.model()->rowCount(); ++i)
                    rows.emplace_back(table.model()->index(i, 0).data().toString(),
                                      table.model()->index(i, 1).data().toString());
                return rows;
            };
            Find<QCheckBox>(window, "details").setChecked(true);
            query.setText("-ЁЖ");
            Click(window, "searchWord");
            const auto hash = results();
            CHECK(hash == Result{{"супер-ёж", "(1, 1), (2, 1)"}, {"mini-ёж", "(2, 2)"}});
            CHECK(Status(window, "indexStatus") == "Найдено слов: 2");
            structure.setCurrentIndex(1);
            CHECK(results() == hash);
            Find<QCheckBox>(window, "details").setChecked(false);
            CHECK(results() == Result{{"супер-ёж", "1, 2"}, {"mini-ёж", "2"}});
            table.selectRow(1);
            CHECK(Find<QComboBox>(window, "wordPage").currentData().toInt() == 2);
            Click(window, "goToWordPage");
            CHECK(tabs.currentIndex() == 0 && Find<QSpinBox>(window, "pageNumber").value() == 2);

            tabs.setCurrentIndex(1);
            query.setText("TA4");
            Click(window, "searchWord");
            CHECK(results() == Result{{"beta42", "2"}, {"beta43", "2"}});
            structure.setCurrentIndex(0);
            CHECK(results() == Result{{"beta42", "2"}, {"beta43", "2"}});
            query.setText(" «TA4!» ");
            Click(window, "searchWord");
            CHECK(results().empty() && Status(window, "indexStatus") == "Найдено слов: 0");
            CHECK(!Find<QPushButton>(window, "goToWordPage").isEnabled());
            query.clear();
            CHECK(table.model()->rowCount() == fullCount);
            Click(window, "searchWord");
            CHECK(table.model()->rowCount() == fullCount);
            query.setText("TA4");
            Click(window, "searchWord");
            mode.setCurrentIndex(0);
            CHECK(results().empty());
            mode.setCurrentIndex(1);
            CHECK(table.model()->rowCount() == 2);

            QTemporaryDir dir;
            CHECK(dir.isValid());
            const auto csv = dir.filePath("полный.csv");
            PickFile(window, "exportIndex", csv);
            Wait([&] { return Status(window, "indexStatus") == "Указатель сохранён"; });
            const auto exported = Contents(csv);
            CHECK(exported.count('\n') == fullCount + 1);
            CHECK(exported.contains("extra,"));
            CHECK(table.model()->rowCount() == 2);
            Click(window, "showAll");
            CHECK(query.text().isEmpty() && table.model()->rowCount() == fullCount);
        }},
        {"Загрузка UTF-8, отклонение плохого файла и экспорт TXT/CSV", [] {
            QTemporaryDir dir;
            CHECK(dir.isValid());
            const auto text = dir.filePath("исходник.txt");
            const auto bad = dir.filePath("ошибка.txt");
            for (const auto& input : {std::pair<QString, QByteArray>{text, "Ёж, ёж! Word 2\nЁЖ\n"},
                                      std::pair<QString, QByteArray>{bad, "\xED\xA0\x80"}}) {
                QFile file(input.first);
                CHECK(file.open(QIODevice::WriteOnly) && file.write(input.second) == input.second.size());
            }
            MainWindow window;
            window.show();
            auto& source = Find<QPlainTextEdit>(window, "sourceText");
            auto& tabs = Find<QTabWidget>(window, "mainTabs");
            PickFile(window, "loadText", text);
            Wait([&] { return source.toPlainText().startsWith("Ёж, ёж!"); });
            PickFile(window, "loadText", bad);
            Wait([&] { return Status(window, "bookStatus").contains("Unicode"); });
            CHECK(source.toPlainText().startsWith("Ёж, ёж!"));
            Click(window, "buildBook");
            Wait([&] { return Status(window, "indexAgreement").contains("совпадают"); });
            tabs.setCurrentIndex(1);
            const auto csv = dir.filePath("индекс.csv");
            PickFile(window, "exportIndex", csv);
            Wait([&] { return Status(window, "indexStatus") == "Указатель сохранён"; });
            CHECK(Contents(csv).contains("ёж,\"1\""));
            Find<QCheckBox>(window, "details").setChecked(true);
            const auto txt = dir.filePath("индекс.txt");
            PickFile(window, "exportIndex", txt, "Текст (*.txt)");
            Wait([&] { return Status(window, "indexStatus") == "Указатель сохранён"; });
            CHECK(Contents(txt).contains("ёж\t(1, 1)"));
        }},
        {"Ошибочный формат страницы сохраняет последнюю книгу и одиночные режимы", [] {
            MainWindow window;
            window.show();
            auto& table = Find<QTableView>(window, "indexTable");
            auto& structure = Find<QComboBox>(window, "bookStructure");
            auto& indexStructure = Find<QComboBox>(window, "indexStructure");
            structure.setCurrentIndex(1);
            Find<QCheckBox>(window, "autoBuckets").setChecked(false);
            SetNumber(window, "buckets", 1);
            Click(window, "demoText");
            Wait([&] { return Find<QPushButton>(window, "buildBook").isEnabled(); });
            Click(window, "buildBook");
            Wait([&] { return table.model()->rowCount() > 0; });
            CHECK(indexStructure.count() == 1 && indexStructure.currentText() == "HashMap");
            int size = table.model()->rowCount();
            SetNumber(window, "lineSize", 1);
            Click(window, "buildBook");
            Wait([&] { return Status(window, "bookStatus").contains("фрагмент длиннее строки"); });
            CHECK(table.model()->rowCount() == size);
            Click(window, "clearText");
            structure.setCurrentIndex(2);
            CHECK(!Find<QSpinBox>(window, "buckets").isEnabled());
            Click(window, "buildBook");
            Wait([&] { return indexStructure.currentText() == "AVLTree"; });
            CHECK(table.model()->rowCount() == 0);
            CHECK(!Find<QSpinBox>(window, "pageNumber").isEnabled());
        }},
        {"Большой пример, отзывчивость и запуск по текущей книге и файлу", [] {
            QTemporaryDir dir;
            CHECK(dir.isValid());
            MainWindow window;
            window.show();
            auto& tabs = Find<QTabWidget>(window, "mainTabs");
            auto& demo = Find<QComboBox>(window, "demoFile");
            auto& build = Find<QPushButton>(window, "buildBook");
            auto& run = Find<QPushButton>(window, "runExperiment");
            auto& source = Find<QComboBox>(window, "experimentSource");
            source.setCurrentIndex(2);
            CHECK(!run.isEnabled());

            demo.setCurrentText("stress.txt");
            Click(window, "demoText");
            Wait([&] { return build.isEnabled(); });
            CHECK(Find<QPlainTextEdit>(window, "sourceText").isReadOnly());
            CHECK(Find<QPlainTextEdit>(window, "sourceText").toPlainText().startsWith("key00000"));
            demo.setCurrentText("large.txt");
            Click(window, "demoText");
            Wait([&] { return build.isEnabled(); });
            CHECK(Find<QPlainTextEdit>(window, "sourceText").toPlainText().startsWith("PRIDE AND PREJUDICE"));

            int ticks = 0;
            QTimer heartbeat;
            QObject::connect(&heartbeat, &QTimer::timeout, &window, [&] { ++ticks; });
            heartbeat.start(1);
            Click(window, "buildBook");
            CHECK(!build.isEnabled());
            Wait([&] { return build.isEnabled(); });
            CHECK(ticks > 0);
            CHECK(Status(window, "bookSummary").contains("122552"));
            CHECK(Status(window, "indexAgreement").contains("совпадают"));
            CHECK(Find<QTableView>(window, "indexTable").model()->rowCount() == 6439);

            tabs.setCurrentIndex(2);
            SetNumber(window, "experimentRepeats", 2);
            CHECK(!Find<QSpinBox>(window, "experimentN").isVisible());
            CHECK(Status(window, "experimentInput").contains("N = 122552, U = 6439"));
            Click(window, "runExperiment");
            Wait([&] { return run.isEnabled(); });
            CHECK(Status(window, "experimentStatus").contains("Готовые вхождения книги"));

            const auto filePath = dir.filePath("пример.txt");
            QFile file(filePath);
            CHECK(file.open(QIODevice::WriteOnly));
            const QByteArray text("Word word Ёж!");
            CHECK(file.write(text) == text.size());
            file.close();
            source.setCurrentIndex(1);
            PickFile(window, "experimentFile", filePath);
            CHECK(Status(window, "experimentInput").contains("пример.txt"));
            Click(window, "runExperiment");
            Wait([&] { return run.isEnabled(); });
            CHECK(Status(window, "experimentInput").contains("N = 3, U = 2"));
            CHECK(Status(window, "experimentStatus").contains("Чтение"));
            CHECK(Status(window, "experimentStatus").contains("Разметка"));
        }},
        {"Три эксперимента, график, CSV и закрытие во время измерений", [] {
            QTemporaryDir dir;
            CHECK(dir.isValid());
            MainWindow window;
            window.show();
            Find<QTabWidget>(window, "mainTabs").setCurrentIndex(2);
            auto& kinds = Find<QComboBox>(window, "experimentKind");
            auto& table = Find<QTableWidget>(window, "experimentTable");
            auto& run = Find<QPushButton>(window, "runExperiment");
            CHECK(Find<QSpinBox>(window, "experimentN").toolTip().contains("повторы"));
            CHECK(Find<QSpinBox>(window, "experimentU").toolTip().contains("не больше N"));
            CHECK(Find<QSpinBox>(window, "experimentGrowth").toolTip().contains("число корзин"));
            SetNumber(window, "experimentN", 1000);
            Click(window, "runExperiment");
            CHECK(Status(window, "experimentStatus").contains("не может превышать"));
            SetNumber(window, "experimentU", 250);
            SetNumber(window, "experimentRepeats", 2);
            for (int mode = 0; mode < 3; ++mode) {
                kinds.setCurrentIndex(mode);
                Click(window, "runExperiment");
                CHECK(!run.isEnabled());
                Wait([&] { return run.isEnabled(); });
                CHECK(table.rowCount() == (mode == 0 ? 2 : mode == 1 ? 4 : 9));
                CHECK(table.horizontalHeaderItem(1)->text() == "Построение, мс");
                CHECK(table.horizontalHeaderItem(5)->text() == "Оценка памяти, КиБ");
                CHECK(table.horizontalHeaderItem(14)->text() == "N" && table.item(0, 14)->text() == "1000");
                Find<QComboBox>(window, "chartMetric").setCurrentIndex(6 + mode);
                CHECK(!window.grab().isNull());
            }
            const auto csv = dir.filePath("опыт.csv");
            PickFile(window, "exportExperiment", csv);
            CHECK(Contents(csv).contains("automatic,HashMap,1000,250"));
            Click(window, "runExperiment");
            CHECK(!window.close());
            Wait([&] { return !window.isVisible(); });
        }}
    });
}
