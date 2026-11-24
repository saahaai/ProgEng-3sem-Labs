#pragma once

#include "BackgroundJob.h"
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
    BackgroundJob<std::vector<experiments::Result>> work_;
    std::vector<experiments::Result> results_;
    QSpinBox* occurrences_;
    QSpinBox* unique_;
    QSpinBox* repeats_;
    QSpinBox* initial_;
    QSpinBox* growth_;
    QSpinBox* seed_;
    QComboBox* experiment_;
    QPushButton* run_;
    QPushButton* save_;
    QLabel* status_;
    QProgressBar* progress_;
    QTableWidget* table_;
    ResultsChart* chart_;
    bool busy_ = false;

    void run();
    void save();
    void showResults();

public:
    explicit ExperimentsTab(QWidget* parent = nullptr);
    bool busy() const { return busy_; }
};
