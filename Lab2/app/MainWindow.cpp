#include "MainWindow.h"
#include "BookTab.h"
#include "ExperimentsTab.h"
#include "IndexTab.h"

#include <QCloseEvent>
#include <QStatusBar>
#include <QTabWidget>
#include <QTimer>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Книга · Алфавитный указатель");
    resize(1160, 740);
    auto* tabs = new QTabWidget;
    tabs->setObjectName("mainTabs");
    book_ = new BookTab;
    index_ = new IndexTab;
    experiments_ = new ExperimentsTab;
    tabs->addTab(book_, "Книга");
    tabs->addTab(index_, "Алфавитный указатель");
    tabs->addTab(experiments_, "Эксперименты");
    setCentralWidget(tabs);
    book_->onBookBuilt = [this](BookDocumentPtr document) {
        index_->setBook(document);
        experiments_->setBook(std::move(document));
    };
    index_->onPageRequested = [this, tabs](std::size_t page) {
        book_->showPage(page);
        tabs->setCurrentWidget(book_);
    };
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (!book_->busy() && !index_->busy() && !experiments_->busy()) {
        event->accept();
        return;
    }
    event->ignore();
    if (waitingToClose_) return;
    waitingToClose_ = true;
    centralWidget()->setEnabled(false);
    statusBar()->showMessage("Завершение фоновых операций перед закрытием…");
    auto* timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this, timer] {
        if (book_->busy() || index_->busy() || experiments_->busy()) return;
        timer->stop();
        close();
    });
    timer->start(100);
}
