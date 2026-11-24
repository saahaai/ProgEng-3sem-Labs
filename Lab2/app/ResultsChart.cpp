#include "ResultsChart.h"
#include "Ui.h"

#include <QPainter>
#include <QLocale>

#include <algorithm>

using experiments::Kind;
using experiments::Result;
using experiments::Structure;

const std::vector<Metric>& chartMetrics() {
    static const std::vector<Metric> metrics{
        {"Построение, мс", [](const Result& r) { return r.buildMs; }, false, 3},
        {"Успешный поиск, нс", [](const Result& r) { return r.hitNs; }, false, 1},
        {"Поиск отсутствующего, нс", [](const Result& r) { return r.missNs; }, false, 1},
        {"Алфавитный вывод, мс", [](const Result& r) { return r.alphabeticalMs; }, false, 3},
        {"Оценка памяти, КиБ", [](const Result& r) { return (r.structuralBytes + r.positionBytes) / 1024.0; }, false, 1},
        {"Текущие коллизии", [](const Result& r) { return double(r.collisions); }, true},
        {"Непустые корзины", [](const Result& r) { return double(r.nonEmptyBuckets); }, true},
        {"Максимальная цепочка", [](const Result& r) { return double(r.maxChain); }, true},
        {"Коэффициент заполнения U/B", [](const Result& r) { return r.load; }, true, 3},
        {"Перестройки", [](const Result& r) { return double(r.rehashes); }, true},
        {"Итоговые корзины", [](const Result& r) { return double(r.finalBuckets); }, true}
    };
    return metrics;
}

QString resultLabel(const Result& row) {
    if (row.structure == Structure::AVL) return "AVLTree";
    if (row.kind == Kind::Comparison) return "HashMap";
    if (row.kind == Kind::Fixed) return QString("B = %1").arg(number(row.settings.initialBuckets));
    return QString("B₀ = %1, ×%2").arg(number(row.settings.initialBuckets), number(row.settings.growthFactor));
}

ResultsChart::ResultsChart(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(110);
    setAccessibleName("График выбранного показателя");
}

void ResultsChart::setResults(const std::vector<Result>& results) {
    results_ = results;
    updateHeight();
}

void ResultsChart::setMetric(std::size_t metric) {
    metric_ = metric;
    updateHeight();
}

void ResultsChart::updateHeight() {
    const bool onlyHash = chartMetrics().at(metric_).hashOnly;
    const auto rows = std::count_if(results_.begin(), results_.end(), [onlyHash](const Result& row) {
        return !onlyHash || row.structure == Structure::Hash;
    });
    setMinimumHeight(qMax(110, 52 + 30 * static_cast<int>(rows)));
    update();
}

void ResultsChart::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), palette().base());
    painter.setPen(palette().text().color());
    if (results_.empty()) {
        painter.drawText(rect(), Qt::AlignCenter, "Запустите эксперимент, чтобы построить график");
        return;
    }

    const auto& metric = chartMetrics().at(metric_);
    painter.drawText(16, 24, QString::fromUtf8(metric.caption));
    double maximum = 0;
    int labelWidth = 0;
    for (const auto& row : results_) {
        if (metric.hashOnly && row.structure != Structure::Hash) continue;
        maximum = std::max(maximum, metric.value(row));
        labelWidth = qMax(labelWidth, fontMetrics().horizontalAdvance(resultLabel(row)));
    }
    constexpr int margin = 16;
    const int start = margin + labelWidth + 16;
    const int available = qMax(1, width() - start - 100);
    painter.setPen(palette().mid().color());
    painter.drawLine(start, 38, start, height() - 12);
    int y = 52;
    const QLocale locale;
    for (const auto& row : results_) {
        if (metric.hashOnly && row.structure != Structure::Hash) continue;
        const auto value = metric.value(row);
        const auto bar = maximum > 0 ? available * value / maximum : 0;
        const QColor color = row.structure == Structure::Hash ? QColor("#157e73") : QColor("#4a62a7");
        painter.setPen(palette().text().color());
        painter.drawText(margin, y + 5, resultLabel(row));
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawRoundedRect(QRectF(start, y - 9, bar, 18), 4, 4);
        painter.setPen(palette().text().color());
        painter.drawText(start + static_cast<int>(bar) + 8, y + 5, locale.toString(value, 'f', metric.decimals));
        y += 30;
    }
}
