#include "IndexTab.h"
#include "KMP.h"
#include "Ui.h"

#include <QAbstractTableModel>
#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QSaveFile>
#include <QSignalBlocker>
#include <QTableView>
#include <QTextStream>
#include <QVBoxLayout>

#include <optional>
#include <vector>

namespace {

QString locations(const Book::Positions& positions, bool details) {
    QString result;
    QTextStream out(&result);
    std::size_t previousPage = 0;
    for (int i = 0; i < positions.GetSize(); ++i) {
        const auto& position = positions.GetRef(i);
        if (!details && position.page == previousPage) continue;
        if (previousPage != 0) out << ", ";
        if (details) out << '(' << number(position.page) << ", " << number(position.line) << ')';
        else out << number(position.page);
        previousPage = position.page;
    }
    out.flush();
    return result;
}

}

class IndexModel : public QAbstractTableModel {
    const DynamicArray<IndexEntry>* rows_ = nullptr;
    const Book::Positions* positions_ = nullptr;
    std::string word_;
    std::optional<std::vector<int>> matches_;
    bool details_ = false;

    const IndexEntry& entryAt(int row) const {
        return rows_->GetRef(matches_ ? (*matches_)[row] : row);
    }

public:
    using QAbstractTableModel::QAbstractTableModel;

    int rowCount(const QModelIndex& parent = {}) const override {
        if (parent.isValid()) return 0;
        if (positions_) return 1;
        if (matches_) return static_cast<int>(matches_->size());
        return rows_ ? rows_->GetSize() : 0;
    }

    int columnCount(const QModelIndex& parent = {}) const override { return parent.isValid() ? 0 : 2; }

    const Book::Positions& positionsAt(int row) const {
        return positions_ ? *positions_ : entryAt(row).positions;
    }

    QVariant data(const QModelIndex& index, int role) const override {
        if (!index.isValid() || index.row() >= rowCount() || role != Qt::DisplayRole) return {};
        if (index.column() == 0)
            return utf8(positions_ ? word_ : entryAt(index.row()).word);
        return locations(positionsAt(index.row()), details_);
    }

    QVariant headerData(int section, Qt::Orientation orientation, int role) const override {
        if (role == Qt::DisplayRole && orientation == Qt::Horizontal) {
            if (section == 0) return QString("Слово");
            return details_ ? QString("Страница, строка") : QString("Страницы");
        }
        return QAbstractTableModel::headerData(section, orientation, role);
    }

    void setRows(const DynamicArray<IndexEntry>* rows, std::optional<std::vector<int>> matches, std::string word,
                 const Book::Positions* positions) {
        beginResetModel();
        rows_ = rows;
        matches_ = std::move(matches);
        word_ = std::move(word);
        positions_ = positions;
        endResetModel();
    }

    void setDetails(bool details) {
        details_ = details;
        Q_EMIT headerDataChanged(Qt::Horizontal, 1, 1);
        if (rowCount() != 0) Q_EMIT dataChanged(index(0, 1), index(rowCount() - 1, 1));
    }
};

void writeIndex(const QString& path, bool csv, bool details, const DynamicArray<IndexEntry>& entries) {
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) throw std::runtime_error(file.errorString().toStdString());
    QTextStream output(&file);
    output << (csv ? "Слово," : "Слово\t") << (details ? "Координаты\n" : "Страницы\n");
    for (int i = 0; i < entries.GetSize(); ++i) {
        const auto& entry = entries.GetRef(i);
        output << utf8(entry.word) << (csv ? ",\"" : "\t") << locations(entry.positions, details)
               << (csv ? "\"\n" : "\n");
    }
    output.flush();
    if (output.status() != QTextStream::Ok || !file.commit())
        throw std::runtime_error("Не удалось сохранить указатель");
}

IndexTab::IndexTab(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    auto* controls = new QHBoxLayout;
    structure_ = new QComboBox;
    structure_->setObjectName("indexStructure");
    structure_->setAccessibleName("Структура указателя");
    details_ = new QCheckBox("Номера строк");
    details_->setObjectName("details");
    searchMode_ = new QComboBox;
    searchMode_->setObjectName("indexSearchMode");
    searchMode_->setAccessibleName("Режим поиска");
    searchMode_->addItem("Точный поиск", false);
    searchMode_->addItem("Поиск подстроки (КМП)", true);
    query_ = new QLineEdit;
    query_->setObjectName("query");
    query_->setPlaceholderText("Слово для поиска");
    query_->setClearButtonEnabled(true);
    search_ = button("searchWord", "Найти");
    search_->setProperty("primary", true);
    showAll_ = button("showAll", "Весь указатель");
    controls->addWidget(structure_);
    controls->addWidget(details_);
    controls->addWidget(searchMode_);
    controls->addWidget(query_, 1);
    controls->addWidget(search_);
    controls->addWidget(showAll_);
    layout->addLayout(controls);

    agreement_ = new QLabel;
    agreement_->setObjectName("indexAgreement");
    layout->addWidget(agreement_);

    model_ = new IndexModel(this);
    table_ = new QTableView;
    table_->setObjectName("indexTable");
    table_->setModel(model_);
    table_->setAlternatingRowColors(true);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->verticalHeader()->hide();
    table_->setWordWrap(false);
    table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Interactive);
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    table_->setColumnWidth(0, 260);
    layout->addWidget(table_, 1);
    selectedLocations_ = new QPlainTextEdit;
    selectedLocations_->setReadOnly(true);
    selectedLocations_->setMaximumHeight(94);
    selectedLocations_->setAccessibleName("Все координаты выбранного слова");
    selectedLocations_->hide();
    layout->addWidget(selectedLocations_);

    auto* actions = new QHBoxLayout;
    pages_ = new QComboBox;
    pages_->setObjectName("wordPage");
    pages_->setAccessibleName("Страница выбранного слова");
    jump_ = button("goToWordPage", "Перейти к странице");
    save_ = button("exportIndex", "Экспорт всего указателя…");
    status_ = new QLabel;
    status_->setObjectName("indexStatus");
    status_->setWordWrap(true);
    actions->addWidget(pages_);
    actions->addWidget(jump_);
    actions->addStretch();
    actions->addWidget(save_);
    layout->addLayout(actions);
    layout->addWidget(status_);

    connect(structure_, &QComboBox::currentIndexChanged, this, &IndexTab::showIndex);
    connect(searchMode_, &QComboBox::currentIndexChanged, this, [this] {
        query_->setPlaceholderText(searchMode_->currentData().toBool() ? "Подстрока для поиска"
                                                                      : "Слово для поиска");
        showIndex();
    });
    connect(details_, &QCheckBox::toggled, this, [this](bool checked) {
        model_->setDetails(checked);
        selectPages();
    });
    connect(search_, &QPushButton::clicked, this, [this] {
        filtered_ = !query_->text().isEmpty();
        showIndex();
    });
    connect(query_, &QLineEdit::returnPressed, search_, &QPushButton::click);
    connect(query_, &QLineEdit::textChanged, this, [this](const QString& text) {
        if (text.isEmpty() && filtered_) {
            filtered_ = false;
            showIndex();
        }
    });
    connect(showAll_, &QPushButton::clicked, query_, &QLineEdit::clear);
    connect(table_->selectionModel(), &QItemSelectionModel::currentRowChanged, this, &IndexTab::selectPages);
    connect(jump_, &QPushButton::clicked, this, [this] {
        if (onPageRequested && pages_->currentIndex() >= 0) onPageRequested(pages_->currentData().toULongLong());
    });
    connect(table_, &QTableView::doubleClicked, this, [this] { jump_->click(); });
    connect(save_, &QPushButton::clicked, this, &IndexTab::saveIndex);
    export_.onFinished(this, [this](const auto& result, const QString& error) {
        save_->setEnabled(document_ != nullptr);
        status_->setText(result ? "Указатель сохранён" : error);
    });
    setBook(nullptr);
}

bool IndexTab::usesHash() const { return structure_->currentData().toBool(); }

const DynamicArray<IndexEntry>* IndexTab::entries() const {
    if (!document_) return nullptr;
    return usesHash() ? &document_->hashEntries : &document_->avlEntries;
}

void IndexTab::setBook(BookDocumentPtr document) {
    const auto old = std::move(document_);
    document_ = std::move(document);
    {
        QSignalBlocker blocked(structure_);
        structure_->clear();
        if (document_ && document_->hasHash()) structure_->addItem("HashMap", true);
        if (document_ && document_->hasAVL()) structure_->addItem("AVLTree", false);
    }
    const bool available = document_ != nullptr;
    for (QWidget* control : {static_cast<QWidget*>(structure_), static_cast<QWidget*>(details_),
                             static_cast<QWidget*>(searchMode_), static_cast<QWidget*>(query_),
                             static_cast<QWidget*>(search_),
                             static_cast<QWidget*>(showAll_)})
        control->setEnabled(available);
    save_->setEnabled(available && !busy());
    if (!available) agreement_->setText("Постройте книгу на первой вкладке");
    else if (document_->hasHash() && document_->hasAVL())
        agreement_->setText(document_->indexesEqual ? "Ключи и координаты HashMap и AVLTree совпадают"
                                                   : "Обнаружено расхождение указателей");
    else agreement_->setText("Для сравнения постройте оба указателя");
    filtered_ = false;
    query_->clear();
    showIndex();
}

void IndexTab::showIndex() {
    const auto* rows = entries();
    const auto query = query_->text();
    std::optional<std::vector<int>> matches;
    std::string key;
    const Book::Positions* positions = nullptr;
    try {
        if (!rows || !filtered_ || query.isEmpty()) {
            status_->clear();
        } else if (searchMode_->currentData().toBool()) {
            key = query.toLower().toStdString();
            const auto prefix = KMP::PrefixFunction(key);
            matches.emplace();
            for (int i = 0; i < rows->GetSize(); ++i) {
                if (KMP::Contains(rows->GetRef(i).word, key, prefix)) {
                    matches->push_back(i);
                }
            }
            status_->setText(QString("Найдено слов: %1").arg(matches->size()));
        } else {
            rows = nullptr;
            key = Book::NormalizeQuery(query.toStdString());
            if (!key.empty())
                positions = usesHash() ? document_->book.GetHashIndex().Find(key)
                                       : document_->book.GetAVLIndex().Find(WordKey{key});
            if (key.empty()) status_->setText("Введите один поисковый ключ");
            else status_->setText(positions ? "Слово найдено" : "Слово отсутствует в указателе");
        }
    } catch (const std::exception& error) {
        rows = nullptr;
        matches.reset();
        status_->setText(QString::fromUtf8(error.what()));
    }
    model_->setRows(rows, std::move(matches), positions ? std::move(key) : std::string{}, positions);
    if (positions) table_->selectRow(0);
    selectPages();
}

void IndexTab::selectPages() {
    pages_->clear();
    const auto row = table_->currentIndex().row();
    const bool selected = row >= 0 && row < model_->rowCount();
    selectedLocations_->setVisible(selected);
    if (selected) {
        const auto& positions = model_->positionsAt(row);
        selectedLocations_->setPlainText(locations(positions, details_->isChecked()));
        const auto unique = Book::UniquePages(positions);
        for (int i = 0; i < unique.GetSize(); ++i) {
            const auto page = unique.GetRef(i);
            pages_->addItem(number(page), static_cast<qulonglong>(page));
        }
    }
    const bool found = pages_->count() != 0;
    pages_->setEnabled(found);
    jump_->setEnabled(found);
}

void IndexTab::saveIndex() {
    QString selected;
    const auto path = QFileDialog::getSaveFileName(this, "Сохранить указатель", "указатель.csv",
                                                  "Таблица (*.csv);;Текст (*.txt)", &selected);
    if (path.isEmpty()) return;
    const bool csv = path.endsWith(".csv", Qt::CaseInsensitive) ||
                     (!path.endsWith(".txt", Qt::CaseInsensitive) && selected.contains("*.csv"));
    const auto filename = path.endsWith(".csv", Qt::CaseInsensitive) || path.endsWith(".txt", Qt::CaseInsensitive)
        ? path : path + (csv ? ".csv" : ".txt");
    save_->setEnabled(false);
    status_->setText("Сохранение указателя…");
    export_.start([document = document_, hash = usesHash(), details = details_->isChecked(), filename, csv] {
        writeIndex(filename, csv, details, hash ? document->hashEntries : document->avlEntries);
        return true;
    });
}
