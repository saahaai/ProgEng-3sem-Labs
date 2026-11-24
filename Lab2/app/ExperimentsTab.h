#pragma once

#include "BackgroundJob.h"
#include "BookDocument.h"
#include "Experiments.h"

#include <QWidget>

class QComboBox;
class QLabel;
class QProgressBar;
class QPushButton;
class QSpinBox;
class QTableWidget;
class ResultsChart;

void writeExperimentCsv(const QString& path, const std::vector<experiments::Result>& rows);

class ExperimentsTab : public QWidget {
    BookDocumentPtr book_;
    QString path_;
    BackgroundJob<std::vector<experiments::Result>> work_;
    std::vector<experiments::Result> results_;
    QSpinBox* occurrences_;
    QSpinBox* unique_;
    QSpinBox* repeats_;
    QSpinBox* initial_;
    QSpinBox* growth_;
    QSpinBox* seed_;
    QComboBox* experiment_;
    QComboBox* source_;
    QPushButton* chooseFile_;
    QLabel* inputSummary_;
    QLabel* occurrencesLabel_;
    QLabel* uniqueLabel_;
    QPushButton* run_;
    QPushButton* save_;
    QLabel* status_;
    QProgressBar* progress_;
    QTableWidget* table_;
    ResultsChart* chart_;
    bool busy_ = false;

    experiments::Source source() const;
    void updateSource();
    void showProgress(experiments::Phase phase, std::size_t completed, std::size_t total);
    void run();
    void save();
    void showResults();

public:
    explicit ExperimentsTab(QWidget* parent = nullptr);
    void setBook(BookDocumentPtr book);
    bool busy() const { return busy_; }
};
