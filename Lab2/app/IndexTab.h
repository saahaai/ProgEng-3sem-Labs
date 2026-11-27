#pragma once

#include "BackgroundJob.h"
#include "BookDocument.h"

#include <QWidget>
#include <functional>

class IndexModel;
class QComboBox;
class QCheckBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QPlainTextEdit;
class QTableView;

void writeIndex(const QString& path, bool csv, bool details, const DynamicArray<IndexEntry>& entries);

class IndexTab : public QWidget {
    BookDocumentPtr document_;
    BackgroundJob<bool> export_;
    IndexModel* model_;
    QComboBox* structure_;
    QComboBox* searchMode_;
    QComboBox* pages_;
    QCheckBox* details_;
    QLineEdit* query_;
    QTableView* table_;
    QPlainTextEdit* selectedLocations_;
    QPushButton* jump_;
    QPushButton* save_;
    QPushButton* search_;
    QPushButton* showAll_;
    QLabel* agreement_;
    QLabel* status_;
    bool filtered_ = false;

    const DynamicArray<IndexEntry>* entries() const;
    bool usesHash() const;
    void showIndex();
    void selectPages();
    void saveIndex();

public:
    explicit IndexTab(QWidget* parent = nullptr);
    void setBook(BookDocumentPtr document);
    bool busy() const { return export_.running(); }
    std::function<void(std::size_t)> onPageRequested;
};
