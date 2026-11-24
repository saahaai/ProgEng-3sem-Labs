#include "BookTab.h"
#include "Ui.h"
#include "Experiments.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFile>
#include <QFileDialog>
#include <QFontDatabase>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QSignalBlocker>
#include <QSplitter>
#include <QTextStream>
#include <QVBoxLayout>

namespace {
constexpr std::size_t PreviewThreshold = 256 * 1024;
constexpr std::size_t PreviewBytes = 16 * 1024;

void field(QGridLayout* layout, int row, int column, const QString& name, QWidget* widget) {
    auto* label = new QLabel(name);
    label->setBuddy(widget);
    layout->addWidget(label, row, column);
    layout->addWidget(widget, row, column + 1);
}

std::shared_ptr<const std::string> readBookText(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) throw std::runtime_error(file.errorString().toStdString());
    if (file.size() > static_cast<qint64>(experiments::MaxTextFileBytes))
        throw InvalidArgumentException("Размер текстового файла должен быть не больше 64 МиБ");
    const auto bytes = file.read(static_cast<qint64>(experiments::MaxTextFileBytes) + 1);
    if (file.error() != QFileDevice::NoError) throw std::runtime_error(file.errorString().toStdString());
    if (bytes.size() > static_cast<qsizetype>(experiments::MaxTextFileBytes))
        throw InvalidArgumentException("Размер текстового файла должен быть не больше 64 МиБ");
    auto text = std::make_shared<const std::string>(bytes.constData(), static_cast<std::size_t>(bytes.size()));
    Book::ValidateUtf8(*text);
    return text;
}

} // namespace

BookTab::BookTab(QWidget* parent) : QWidget(parent) {
    Q_INIT_RESOURCE(lab2_demo);
    auto* layout = new QVBoxLayout(this);
    auto* settings = new QGridLayout;
    pageSize_ = spinBox("pageSize", 1, 1000000, 150);
    lineSize_ = spinBox("lineSize", 1, 1000000, 54);
    buckets_ = spinBox("buckets", 1, 1000000, 16);
    structures_ = new QComboBox;
    structures_->setObjectName("bookStructure");
    structures_->addItem("HashMap и AVLTree", static_cast<int>(IndexMode::Both));
    structures_->addItem("HashMap", static_cast<int>(IndexMode::Hash));
    structures_->addItem("AVLTree", static_cast<int>(IndexMode::AVL));
    automatic_ = new QCheckBox("Автоперестройка");
    automatic_->setObjectName("autoBuckets");
    automatic_->setChecked(true);
    buildButton_ = button("buildBook", "Построить книгу");
    buildButton_->setProperty("primary", true);
    field(settings, 0, 0, "Символов на странице", pageSize_);
    field(settings, 0, 2, "Символов в строке", lineSize_);
    field(settings, 1, 0, "Начальные корзины", buckets_);
    field(settings, 1, 2, "Структура", structures_);
    settings->addWidget(automatic_, 0, 4);
    settings->addWidget(buildButton_, 1, 4);
    layout->addLayout(settings);

    auto* pane = new QSplitter;
    pane->setChildrenCollapsible(false);
    auto* input = new QWidget;
    auto* inputLayout = new QVBoxLayout(input);
    inputLayout->setContentsMargins(0, 0, 8, 0);
    auto* actions = new QHBoxLayout;
    loadButton_ = button("loadText", "Открыть .txt…");
    demos_ = new QComboBox;
    demos_->setObjectName("demoFile");
    demos_->setAccessibleName("Демонстрационный файл");
    demos_->addItems({"small.txt", "mixed.txt", "large.txt", "stress.txt"});
    demoButton_ = button("demoText", "Загрузить пример");
    clearButton_ = button("clearText", "Очистить");
    actions->addWidget(loadButton_);
    actions->addWidget(demos_);
    actions->addWidget(demoButton_);
    actions->addWidget(clearButton_);
    actions->addStretch();
    source_ = new QPlainTextEdit;
    source_->setObjectName("sourceText");
    source_->setPlaceholderText("Введите текст или откройте UTF-8 файл");
    auto* sourceLabel = new QLabel("Исходный текст");
    sourceLabel->setBuddy(source_);
    inputLayout->addWidget(sourceLabel);
    inputLayout->addLayout(actions);
    inputLayout->addWidget(source_);
    pane->addWidget(input);

    auto* output = new QWidget;
    auto* outputLayout = new QVBoxLayout(output);
    outputLayout->setContentsMargins(8, 0, 0, 0);
    auto* navigation = new QHBoxLayout;
    previous_ = button("previousPage", "←");
    previous_->setAccessibleName("Предыдущая страница");
    next_ = button("nextPage", "→");
    next_->setAccessibleName("Следующая страница");
    page_ = spinBox("pageNumber", 1, 1, 1);
    page_->setAccessibleName("Номер страницы");
    page_->setKeyboardTracking(false);
    pageCount_ = new QLabel;
    navigation->addWidget(previous_);
    navigation->addWidget(page_);
    navigation->addWidget(pageCount_);
    navigation->addWidget(next_);
    navigation->addStretch();
    pageText_ = new QPlainTextEdit;
    pageText_->setObjectName("pageText");
    pageText_->setReadOnly(true);
    pageText_->setLineWrapMode(QPlainTextEdit::NoWrap);
    pageText_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    outputLayout->addWidget(new QLabel("Страница книги"));
    outputLayout->addLayout(navigation);
    outputLayout->addWidget(pageText_);
    pane->addWidget(output);
    pane->setSizes({500, 500});
    layout->addWidget(pane, 1);

    summary_ = new QLabel("Книга ещё не построена");
    summary_->setObjectName("bookSummary");
    status_ = new QLabel;
    status_->setObjectName("bookStatus");
    status_->setWordWrap(true);
    progress_ = new QProgressBar;
    progress_->setRange(0, 0);
    progress_->hide();
    layout->addWidget(summary_);
    layout->addWidget(status_);
    layout->addWidget(progress_);

    connect(buildButton_, &QPushButton::clicked, this, &BookTab::build);
    connect(loadButton_, &QPushButton::clicked, this, &BookTab::load);
    connect(demoButton_, &QPushButton::clicked, this, [this] {
        loadText(":/demo/" + demos_->currentText());
    });
    connect(clearButton_, &QPushButton::clicked, this, [this] {
        largeText_.reset();
        source_->setReadOnly(false);
        source_->clear();
        source_->setToolTip({});
    });
    connect(previous_, &QPushButton::clicked, page_, &QSpinBox::stepDown);
    connect(next_, &QPushButton::clicked, page_, &QSpinBox::stepUp);
    connect(page_, &QSpinBox::valueChanged, this, &BookTab::renderPage);
    connect(source_, &QPlainTextEdit::textChanged, this, &BookTab::markEdited);
    for (auto* box : {pageSize_, lineSize_, buckets_})
        connect(box, &QSpinBox::valueChanged, this, &BookTab::markEdited);
    connect(automatic_, &QCheckBox::toggled, this, &BookTab::markEdited);
    connect(structures_, &QComboBox::currentIndexChanged, this, [this] {
        const bool hashEnabled = static_cast<IndexMode>(structures_->currentData().toInt()) != IndexMode::AVL;
        buckets_->setEnabled(hashEnabled);
        automatic_->setEnabled(hashEnabled);
        markEdited();
    });

    build_.onFinished(this, [this](const auto& result, const QString& error) {
        setBusy(false, error);
        if (!result) return;
        document_ = *result;
        const auto& book = document_->book;
        {
            const QSignalBlocker block(page_);
            page_->setMaximum(qMax(1, static_cast<int>(book.PageCount())));
            page_->setValue(1);
        }
        renderPage();
        const auto unique = document_->hasHash() ? book.GetHashIndex().Size() : book.GetAVLIndex().Size();
        summary_->setText(QString("Страниц: %1   ·   Вхождений: %2   ·   Уникальных ключей: %3")
                              .arg(number(book.PageCount()), number(book.GetOccurrences().GetSize()), number(unique)));
        if (onBookBuilt) onBookBuilt(document_);
    });
    load_.onFinished(this, [this](const auto& result, const QString& error) {
        setBusy(false, error);
        if (!result) return;
        const auto& text = **result;
        largeText_ = text.size() > PreviewThreshold ? *result : nullptr;
        if (largeText_) {
            std::size_t end = PreviewBytes;
            while ((static_cast<unsigned char>(text[end]) & 0xC0) == 0x80) --end;
            source_->setPlainText(QString::fromUtf8(text.data(), static_cast<qsizetype>(end)));
            const QString preview = "Показано начало большого файла. При построении используется весь текст.";
            source_->setToolTip(preview);
            status_->setText(preview);
        } else {
            source_->setPlainText(utf8(text));
            source_->setToolTip({});
        }
        source_->setReadOnly(largeText_ != nullptr);
    });
    renderPage();
}

void BookTab::setBusy(bool busy, const QString& message) {
    busy_ = busy;
    status_->setText(message);
    progress_->setRange(0, 0);
    progress_->setVisible(busy);
    source_->setReadOnly(busy || largeText_ != nullptr);
    demos_->setDisabled(busy);
    for (auto* control : {buildButton_, loadButton_, demoButton_, clearButton_})
        control->setDisabled(busy);
    for (auto* box : {pageSize_, lineSize_}) box->setDisabled(busy);
    structures_->setDisabled(busy);
    const bool hashEnabled = !busy && static_cast<IndexMode>(structures_->currentData().toInt()) != IndexMode::AVL;
    buckets_->setEnabled(hashEnabled);
    automatic_->setEnabled(hashEnabled);
}

void BookTab::markEdited() {
    if (document_) status_->setText("Параметры или текст изменены. Постройте книгу заново.");
}

void BookTab::build() {
    auto source = largeText_ ? QString{} : source_->toPlainText();
    const auto mode = static_cast<IndexMode>(structures_->currentData().toInt());
    const int pageSize = pageSize_->value(), lineSize = lineSize_->value(), buckets = buckets_->value();
    const bool resize = automatic_->isChecked();
    setBusy(true, "Разметка текста и построение индексов…");
    build_.start([this, source = std::move(source), large = largeText_, mode, pageSize, lineSize, buckets, resize] {
        auto text = large ? *large : source.toStdString();
        const auto beforeSnapshot = [this] {
            QMetaObject::invokeMethod(this, [this] {
                if (build_.running()) status_->setText("Формирование полного алфавитного указателя…");
            }, Qt::QueuedConnection);
        };
        return BookDocumentPtr(std::make_shared<BookDocument>(std::move(text), pageSize, lineSize, mode,
                                                              buckets, resize, beforeSnapshot));
    });
}

void BookTab::load() {
    const auto path = QFileDialog::getOpenFileName(this, "Открыть текст UTF-8", {}, "Текстовые файлы (*.txt)");
    if (!path.isEmpty()) loadText(path);
}

void BookTab::loadText(const QString& path) {
    setBusy(true, "Чтение файла…");
    load_.start([path] { return readBookText(path); });
}

void BookTab::showPage(std::size_t page) {
    if (document_ && page != 0 && page <= document_->book.PageCount()) page_->setValue(static_cast<int>(page));
}

void BookTab::renderPage() {
    const auto count = document_ ? document_->book.PageCount() : 0;
    page_->setEnabled(count != 0);
    previous_->setEnabled(page_->value() > 1);
    next_->setEnabled(static_cast<std::size_t>(page_->value()) < count);
    pageCount_->setText(QString("из %1").arg(number(count)));
    QString pageText;
    if (count != 0) {
        QTextStream output(&pageText);
        const auto& lines = document_->book.GetPage(page_->value()).lines;
        const int width = QString::number(lines.GetSize()).size();
        for (int i = 0; i < lines.GetSize(); ++i) {
            if (i > 0) output << '\n';
            output << QString::number(i + 1).rightJustified(width) << "  │  " << utf8(lines.GetRef(i));
        }
        output.flush();
    }
    pageText_->setPlainText(pageText);
}
