#pragma once

#include "Experiments.h"

#include <QWidget>

struct Metric {
    const char* caption;
    double (*value)(const experiments::Result&);
    bool hashOnly = false;
    int decimals = 0;
};

const std::vector<Metric>& chartMetrics();
QString resultLabel(const experiments::Result& row);

class ResultsChart : public QWidget {
    std::vector<experiments::Result> results_;
    std::size_t metric_ = 0;
    void updateHeight();

protected:
    void paintEvent(QPaintEvent* event) override;

public:
    explicit ResultsChart(QWidget* parent = nullptr);
    void setResults(const std::vector<experiments::Result>& results);
    void setMetric(std::size_t metric);
};
