#include <iostream>
#include <ostream>

#include "MainWindow.h"

#include <QApplication>
#include <QLibraryInfo>
#include <QLocale>
#include <QTranslator>
#include "Book.h"
#include "HashMap.h"
#include <limits>
#include "DynamicArray.h"
#include "exceptions.h"
#include "../core/KMP.h"

// до 90 можно доделать так чтобы искать подстроки в алф указателе(уже в выводе по сути). + исправить замечания


int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("Книга");
    app.setStyle("Fusion");
    QLocale::setDefault(QLocale(QLocale::Russian, QLocale::Russia));
    QTranslator translator;
    if (translator.load("qtbase_ru", QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        app.installTranslator(&translator);

    app.setStyleSheet(R"(
        QMainWindow, QTabWidget::pane { background: #f4f7fa; }
        QWidget { color: #172839; font-size: 14px; }
        QTabWidget::pane { border: 1px solid #d4dfe7; }
        QTabBar::tab { background: #e7edf3; padding: 11px 20px; }
        QTabBar::tab:selected { background: #f4f7fa; border-bottom: 3px solid #157e73; }
        QPushButton { padding: 7px 12px; border-radius: 5px; background: #fff; border: 1px solid #bccbd7; }
        QPushButton:hover { background: #e7f2f2; }
        QPushButton:pressed { background: #d1e7e4; }
        QPushButton[primary="true"] { background: #157e73; color: white; border-color: #157e73; font-weight: 600; }
        QPushButton[primary="true"]:hover { background: #11695f; }
        QPushButton:disabled, QPushButton[primary="true"]:disabled { color: #586979; background: #e8edf1; border-color: #d4dfe7; }
        QPlainTextEdit, QLineEdit, QComboBox, QTableView { background: white; border: 1px solid #bccbd7; border-radius: 4px; }
        QLineEdit, QComboBox { padding: 5px; }
        QPlainTextEdit { padding: 6px; }
        QTableView { alternate-background-color: #eef4f8; selection-background-color: #c6e4e0; selection-color: #172839; }
        QHeaderView::section { background: #e4edf3; padding: 7px; border: 0; border-right: 1px solid #d4dfe7; }
        QLabel#bookSummary, QLabel#indexAgreement { font-weight: 600; color: #155c56; }
        QProgressBar { border: 0; background: #deebe9; border-radius: 4px; max-height: 8px; }
        QProgressBar::chunk { background: #157e73; }
        QPushButton:focus, QLineEdit:focus, QPlainTextEdit:focus, QComboBox:focus { border-color: #157e73; }
    )");

    MainWindow window;
    window.show();
    return app.exec();
}
