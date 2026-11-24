#pragma once

#include "BackgroundJob.h"
#include "BookDocument.h"

#include <QWidget>

#include <functional>

class QCheckBox;
class QComboBox;
class QLabel;
class QPlainTextEdit;
class QProgressBar;
class QPushButton;
class QSpinBox;

class BookTab : public QWidget {
    BookDocumentPtr document_;
    BackgroundJob<BookDocumentPtr> build_;
    using TextPtr = std::shared_ptr<const std::string>;
    TextPtr largeText_;
    BackgroundJob<TextPtr> load_;

    QPlainTextEdit* source_;
    QPlainTextEdit* pageText_;
    QSpinBox* pageSize_;
    QSpinBox* lineSize_;
    QSpinBox* buckets_;
    QSpinBox* page_;
    QCheckBox* automatic_;
    QComboBox* structures_;
    QComboBox* demos_;
    QPushButton* buildButton_;
    QPushButton* loadButton_;
    QPushButton* clearButton_;
    QPushButton* demoButton_;
    QPushButton* previous_;
    QPushButton* next_;
    QLabel* summary_;
    QLabel* status_;
    QLabel* pageCount_;
    QProgressBar* progress_;
    bool busy_ = false;

    void setBusy(bool busy, const QString& message);
    void renderPage();
    void markEdited();
    void build();
    void load();
    void loadText(const QString& path);

public:
    explicit BookTab(QWidget* parent = nullptr);
    std::function<void(BookDocumentPtr)> onBookBuilt;
    void showPage(std::size_t page);
    bool busy() const { return busy_; }
};
