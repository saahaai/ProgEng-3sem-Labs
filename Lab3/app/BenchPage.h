#pragma once
#include <QtWidgets>
#include <atomic>

class BenchPage : public QWidget {
    QComboBox *experiment, *preset, *metric, *filter;
    QLabel *description, *source, *progress;
    QPushButton *go, *cancel, *options, *archive;
    QProgressBar *progressBar;
    QTableWidget *table;
    QWidget *plot;
    QByteArray csv;
    QMap<QString, QString> settings;
    QThread *worker = nullptr;
    std::atomic_bool stopping{false};
    void defaults();
    void configure();
    void launch();
    void loadArchive();
    void display(QByteArray, QString);
    void chart();

  public:
    BenchPage();
    ~BenchPage() override;
};
