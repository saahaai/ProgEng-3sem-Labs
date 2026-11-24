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

QString readBookText(const QString& path);

class BookTab : public QWidget {
    BookDocumentPtr document_;
    BackgroundJob<BookDocumentPtr> build_;
    BackgroundJob<QString> load_;

    QPlainTextEdit* source_;
    QPlainTextEdit* pageText_;
    QSpinBox* pageSize_;
    QSpinBox* lineSize_;
    QSpinBox* buckets_;
    QSpinBox* page_;
    QCheckBox* automatic_;
    QComboBox* structures_;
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

public:
    explicit BookTab(QWidget* parent = nullptr);
    std::function<void(BookDocumentPtr)> onBookBuilt;
    void showPage(std::size_t page);
    bool busy() const { return busy_; }
};
