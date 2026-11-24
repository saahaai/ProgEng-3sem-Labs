#pragma once

#include <QPushButton>
#include <QSpinBox>
#include <QString>

inline QSpinBox* spinBox(const char* name, int min, int max, int initial) {
    auto* box = new QSpinBox;
    box->setObjectName(QString::fromLatin1(name));
    box->setRange(min, max);
    box->setValue(initial);
    box->setGroupSeparatorShown(true);
    // Размер поля задаётся отдельно, чтобы Fusion сам размещал кнопки со стрелками.
    box->setMinimumHeight(30);
    return box;
}

inline QPushButton* button(const char* name, const QString& caption) {
    auto* result = new QPushButton(caption);
    result->setObjectName(QString::fromLatin1(name));
    return result;
}

inline QString number(std::size_t value) { return QString::number(static_cast<qulonglong>(value)); }
inline QString utf8(const std::string& text) {
    return QString::fromUtf8(text.data(), static_cast<qsizetype>(text.size()));
}
