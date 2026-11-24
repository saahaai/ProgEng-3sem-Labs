#pragma once

#include <QMainWindow>

class BookTab;
class IndexTab;
class ExperimentsTab;
class QCloseEvent;

class MainWindow : public QMainWindow {
    BookTab* book_;
    IndexTab* index_;
    ExperimentsTab* experiments_;
    bool waitingToClose_ = false;

protected:
    void closeEvent(QCloseEvent* event) override;

public:
    explicit MainWindow(QWidget* parent = nullptr);
};
