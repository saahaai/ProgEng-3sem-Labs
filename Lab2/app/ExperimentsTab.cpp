#include "ExperimentsTab.h"
#include "ResultsChart.h"
#include "Ui.h"

#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QProgressBar>
#include <QSaveFile>
#include <QScrollArea>
#include <QSplitter>
#include <QTableWidget>
#include <QVBoxLayout>

#include <sstream>

using namespace experiments;

void writeExperimentCsv(const QString& path, const std::vector<Result>& rows) {
    std::ostringstream buffer;
    WriteCsv(buffer, rows);
    const auto data = QByteArray::fromStdString(buffer.str());
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit())
        throw std::runtime_error("Не удалось сохранить результаты");
}

ExperimentsTab::ExperimentsTab(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    auto* settings = new QGridLayout;
    auto field = [settings](int row, int column, const QString& caption, QWidget* widget) {
        auto* label = new QLabel(caption);
        label->setBuddy(widget);
        label->setToolTip(widget->toolTip());
        settings->addWidget(label, row, column);
        settings->addWidget(widget, row, column + 1);
        return label;
    };
    experiment_ = new QComboBox;
    experiment_->setObjectName("experimentKind");
    experiment_->addItem("HashMap и AVLTree", static_cast<int>(Kind::Comparison));
    experiment_->addItem("Фиксированные корзины", static_cast<int>(Kind::Fixed));
    experiment_->addItem("Автоматическое расширение", static_cast<int>(Kind::Automatic));
    experiment_->setAccessibleName("Вид эксперимента");
    run_ = button("runExperiment", "Запустить");
    run_->setProperty("primary", true);
    save_ = button("exportExperiment", "Экспорт CSV…");
    save_->setEnabled(false);
    source_ = new QComboBox;
    source_->setObjectName("experimentSource");
    source_->setAccessibleName("Источник данных");
    source_->addItem("Сгенерированные данные", static_cast<int>(Source::Generated));
    source_->addItem("Файл UTF-8", static_cast<int>(Source::File));
    source_->addItem("Текущая книга", static_cast<int>(Source::Book));
    chooseFile_ = button("experimentFile", "Открыть .txt…");
    auto* actions = new QHBoxLayout;
    actions->addWidget(source_);
    actions->addWidget(chooseFile_);
    actions->addWidget(experiment_);
    actions->addWidget(run_);
    actions->addStretch();
    actions->addWidget(save_);
    layout->addLayout(actions);

    occurrences_ = spinBox("experimentN", 1, 1000000, 40000);
    unique_ = spinBox("experimentU", 1, 1000000, 10000);
    repeats_ = spinBox("experimentRepeats", 2, 30, 5);
    initial_ = spinBox("experimentBuckets", 1, 1000000, 16);
    growth_ = spinBox("experimentGrowth", 2, 8, 4);
    seed_ = spinBox("experimentSeed", 0, 2147483647, 2026);
    occurrences_->setToolTip("N — общее число вхождений слов, включая повторы.");
    unique_->setToolTip("U — число разных ключей. Должно быть не больше N.");
    growth_->setToolTip("Во сколько раз увеличивается число корзин HashMap при расширении. "
                        "В режиме автоматического расширения выбранное значение сравнивается с 2 и 3.");
    occurrencesLabel_ = field(0, 0, "Вхождений N", occurrences_);
    uniqueLabel_ = field(0, 2, "Уникальных U", unique_);
    field(0, 4, "Повторов", repeats_);
    field(1, 0, "Начальные корзины", initial_);
    field(1, 2, "Коэффициент роста", growth_);
    field(1, 4, "Зерно генератора", seed_);
    layout->addLayout(settings);

    inputSummary_ = new QLabel;
    inputSummary_->setObjectName("experimentInput");
    inputSummary_->setTextFormat(Qt::PlainText);
    inputSummary_->setWordWrap(true);
    layout->addWidget(inputSummary_);
    status_ = new QLabel;
    status_->setObjectName("experimentStatus");
    status_->setWordWrap(true);
    progress_ = new QProgressBar;
    progress_->setRange(0, 0);
    progress_->hide();
    layout->addWidget(status_);
    layout->addWidget(progress_);

    auto* splitter = new QSplitter(Qt::Vertical);
    table_ = new QTableWidget;
    table_->setObjectName("experimentTable");
    table_->setAlternatingRowColors(true);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->verticalHeader()->hide();
    table_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    splitter->addWidget(table_);

    auto* chartPanel = new QWidget;
    auto* chartLayout = new QVBoxLayout(chartPanel);
    chartLayout->setContentsMargins(0, 4, 0, 0);
    auto* metric = new QComboBox;
    metric->setObjectName("chartMetric");
    metric->setAccessibleName("Показатель на графике");
    for (const auto& item : chartMetrics()) metric->addItem(QString::fromUtf8(item.caption));
    chartLayout->addWidget(metric, 0, Qt::AlignLeft);
    chart_ = new ResultsChart;
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setWidget(chart_);
    chartLayout->addWidget(scroll, 1);
    splitter->addWidget(chartPanel);
    splitter->setChildrenCollapsible(false);
    splitter->setSizes({290, 290});
    layout->addWidget(splitter, 1);

    connect(run_, &QPushButton::clicked, this, &ExperimentsTab::run);
    connect(source_, &QComboBox::currentIndexChanged, this, &ExperimentsTab::updateSource);
    connect(chooseFile_, &QPushButton::clicked, this, [this] {
        const auto path = QFileDialog::getOpenFileName(this, "Выбрать текст UTF-8", path_, "Текстовые файлы (*.txt)");
        if (path.isEmpty()) return;
        path_ = path;
        updateSource();
    });
    connect(save_, &QPushButton::clicked, this, &ExperimentsTab::save);
    connect(metric, &QComboBox::currentIndexChanged, this, [this](int selected) {
        chart_->setMetric(static_cast<std::size_t>(selected));
    });
    connect(experiment_, &QComboBox::currentIndexChanged, this, [this] {
        const auto kind = static_cast<Kind>(experiment_->currentData().toInt());
        initial_->setEnabled(kind != Kind::Fixed);
        growth_->setEnabled(kind != Kind::Fixed);
        growth_->setMinimum(kind == Kind::Automatic ? 4 : 2);
    });
    work_.onFinished(this, [this](const auto& result, const QString& error) {
        busy_ = false;
        source_->setEnabled(true);
        progress_->hide();
        updateSource();
        if (result) {
            results_ = *result;
            showResults();
        } else {
            status_->setText(error);
            if (source() == Source::File && error.contains("N = 0, U = 0"))
                inputSummary_->setText(inputSummary_->text() + "   ·   N = 0, U = 0");
        }
        save_->setEnabled(!results_.empty());
    });
    updateSource();
    showResults();
}

Source ExperimentsTab::source() const {
    return static_cast<Source>(source_->currentData().toInt());
}

void ExperimentsTab::updateSource() {
    const auto input = source();
    const bool generated = input == Source::Generated;
    occurrences_->setEnabled(generated && !busy_);
    unique_->setEnabled(generated && !busy_);
    occurrences_->setVisible(generated);
    unique_->setVisible(generated);
    occurrencesLabel_->setVisible(generated);
    uniqueLabel_->setVisible(generated);
    chooseFile_->setVisible(input == Source::File);
    chooseFile_->setEnabled(!busy_);
    run_->setEnabled(!busy_ && (generated || (input == Source::File ? !path_.isEmpty() : book_ != nullptr)));

    QString message;
    if (input == Source::File) {
        if (path_.isEmpty()) message = "Выберите текстовый файл";
        else {
            const QFileInfo info(path_);
            message = QString("%1   ·   %2 байт").arg(info.fileName(), QLocale().toString(info.size()));
        }
    } else if (input == Source::Book) {
        if (!book_) message = "Сначала постройте книгу на первой вкладке";
        else {
            const auto& book = book_->book;
            const auto unique = book_->hasHash() ? book.GetHashIndex().Size() : book.GetAVLIndex().Size();
            message = QString("Текущая книга   ·   N = %1, U = %2")
                .arg(number(book.GetOccurrences().GetSize()), number(unique));
        }
    }
    inputSummary_->setText(message);
    inputSummary_->setVisible(!message.isEmpty());
}

void ExperimentsTab::setBook(BookDocumentPtr book) {
    book_ = std::move(book);
    if (!busy_ && source() == Source::Book) updateSource();
}

void ExperimentsTab::showProgress(Phase phase, std::size_t completed, std::size_t total) {
    if (!busy_) return;
    switch (phase) {
        case Phase::Reading: status_->setText("Чтение файла…"); break;
        case Phase::Layout: status_->setText("Разметка текста…"); break;
        case Phase::Preparing: status_->setText("Подготовка данных и поисковых запросов…"); break;
        case Phase::Measuring: status_->setText("Измерения по конфигурациям…"); break;
    }
    progress_->setRange(0, static_cast<int>(total));
    progress_->setValue(static_cast<int>(completed));
}

void ExperimentsTab::run() {
    const auto input = source();
    if (input == Source::Generated && unique_->value() > occurrences_->value()) {
        status_->setText("Число уникальных ключей U не может превышать N");
        return;
    }

    const Settings settings{static_cast<std::size_t>(occurrences_->value()), static_cast<std::size_t>(unique_->value()),
                            repeats_->value(), static_cast<std::size_t>(initial_->value()),
                            static_cast<std::size_t>(growth_->value()), static_cast<std::uint32_t>(seed_->value())};
    const auto kind = static_cast<Kind>(experiment_->currentData().toInt());
    busy_ = true;
    source_->setEnabled(false);
    updateSource();
    save_->setEnabled(false);
    progress_->show();
    showProgress(Phase::Preparing, 0, 0);
    work_.start([this, kind, settings, input, book = book_, path = path_] {
        const Progress update = [this](Phase phase, std::size_t completed, std::size_t total) {
            QMetaObject::invokeMethod(this, [this, phase, completed, total] {
                showProgress(phase, completed, total);
            }, Qt::QueuedConnection);
        };
        if (input == Source::File) return RunFile(kind, settings, std::filesystem::u8path(path.toStdString()), update);
        if (input == Source::Book) return RunBook(kind, settings, book->book, update);
        return Run(kind, settings, update);
    });
}

void ExperimentsTab::showResults() {
    const QStringList header{"Конфигурация", "Построение, мс", "Найдено, нс", "Отсутствует, нс",
                             "Указатель, мс", "Оценка памяти, КиБ", "Коллизии", "Перестройки",
                             "Нач. корзины", "Рост", "Итог. корзины", "Непустые", "Длина цепочки",
                             "U/B", "N", "U"};
    table_->setColumnCount(header.size());
    table_->setHorizontalHeaderLabels(header);
    table_->setRowCount(static_cast<int>(results_.size()));
    const QLocale locale;
    for (int i = 0; i < table_->rowCount(); ++i) {
        const auto& r = results_[i];
        const auto& s = r.settings;
        const bool hash = r.structure == Structure::Hash;
        const QString na = "—";
        const QStringList cells{resultLabel(r),
            locale.toString(r.buildMs, 'f', 3), locale.toString(r.hitNs, 'f', 1),
            locale.toString(r.missNs, 'f', 1), locale.toString(r.alphabeticalMs, 'f', 3),
            locale.toString((r.structuralBytes + r.positionBytes) / 1024.0, 'f', 1),
            hash ? number(r.collisions) : na, hash ? number(r.rehashes) : na,
            hash ? number(s.initialBuckets) : na, hash && r.kind != Kind::Fixed ? number(s.growthFactor) : na,
            hash ? number(r.finalBuckets) : na, hash ? number(r.nonEmptyBuckets) : na,
            hash ? number(r.maxChain) : na, hash ? locale.toString(r.load, 'f', 3) : na,
            number(s.occurrences), number(s.unique)};
        for (int column = 0; column < cells.size(); ++column)
            table_->setItem(i, column, new QTableWidgetItem(cells.at(column)));
    }
    chart_->setResults(results_);
    if (results_.empty()) {
        status_->setText("Время и статистика появятся после запуска");
        return;
    }

    const auto& first = results_.front();
    const auto counts = QString("N = %1, U = %2")
        .arg(number(first.settings.occurrences), number(first.settings.unique));
    QString message = QString("Медиана %1 запусков").arg(number(first.settings.repeats));
    if (first.source == Source::File) {
        inputSummary_->setText(QString("%1   ·   %2 байт   ·   %3")
            .arg(utf8(first.fileName), locale.toString(static_cast<qulonglong>(first.fileBytes)), counts));
        message += QString("   ·   Чтение: %1 мс").arg(locale.toString(first.readMs, 'f', 2));
    } else if (first.source == Source::Book) {
        message += QString("   ·   Готовые вхождения книги, %1").arg(counts);
    } else {
        message = counts + "   ·   " + message;
    }
    if (first.source != Source::Book)
        message += QString("   ·   Разметка: %1 мс").arg(locale.toString(first.layoutMs, 'f', 2));
    if (first.kind == Kind::Comparison) message += "   ·   Указатели совпадают";
#ifndef NDEBUG
    message += "   ·   Отладочная сборка";
#endif
    status_->setText(message);
}

void ExperimentsTab::save() {
    auto path = QFileDialog::getSaveFileName(this, "Сохранить результаты", "эксперименты.csv", "Таблица (*.csv)");
    if (path.isEmpty()) return;
    if (!path.endsWith(".csv", Qt::CaseInsensitive)) path += ".csv";
    try {
        writeExperimentCsv(path, results_);
        if (!status_->text().endsWith("Результаты сохранены"))
            status_->setText(status_->text() + "   ·   Результаты сохранены");
    } catch (const std::exception& error) {
        status_->setText(QString::fromUtf8(error.what()));
    }
}
