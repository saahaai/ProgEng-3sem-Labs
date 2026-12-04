#include "Workspace.h"
#include "BenchPage.h"

static void theme(bool light) {
    QPalette p;
    p.setColor(QPalette::Window, light ? QColor("#edf1f5") : QColor("#161d26"));
    p.setColor(QPalette::WindowText, light ? QColor("#243345") : QColor("#e1e9f3"));
    p.setColor(QPalette::Base, light ? Qt::white : QColor("#101720"));
    p.setColor(QPalette::AlternateBase, light ? QColor("#f3f7fa") : QColor("#18212d"));
    p.setColor(QPalette::Text, p.windowText().color());
    p.setColor(QPalette::Button, light ? QColor("#ffffff") : QColor("#222e3c"));
    p.setColor(QPalette::ButtonText, p.windowText().color());
    p.setColor(QPalette::Highlight, QColor("#326bb1"));
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, QColor("#778391"));
    qApp->setPalette(p);
    qApp->setStyleSheet(QString(R"(
        QWidget {font-size:13px;} QWidget#mast {background:#111b28;border-bottom:1px solid #304055;}
        QLabel#brand {font-size:25px;font-weight:750;color:#eef5ff;} QLabel#section {font-size:12px;font-weight:700;color:%1;}
        QPushButton,QComboBox,QLineEdit,QSpinBox,QDoubleSpinBox {padding:6px 8px;border:1px solid %2;border-radius:6px;background:palette(button);}
        QPushButton:hover {border-color:#6794ce;} QPushButton#primary {background:#3875bc;color:white;font-weight:700;border-color:#4f89ce;}
        QTabWidget::pane {border:0;} QTabBar::tab {padding:12px 22px;border-bottom:2px solid transparent;}
        QTabBar::tab:selected {color:%1;border-color:#659be2;font-weight:bold;}
        QTableView {border:1px solid %2;border-radius:5px;gridline-color:%2;}
        QHeaderView::section {background:palette(button);padding:5px;border:0;border-right:1px solid %2;}
        QSplitter::handle {background:%2;} QScrollArea {border:0;}
    )")
                            .arg(light ? "#305780" : "#a0bde2", light ? "#cad5e0" : "#304052"));
}
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setApplicationName("GraphLab");
    app.setStyle("Fusion");
    theme(false);
    QWidget window;
    window.setWindowTitle("GraphLab · Лаборатория графов");
    auto *root = new QVBoxLayout(&window);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    auto *mast = new QWidget;
    mast->setObjectName("mast");
    auto *header = new QHBoxLayout(mast);
    header->setContentsMargins(18, 8, 18, 8);
    QPixmap icon(40, 40);
    icon.fill(Qt::transparent);
    {
        QPainter p(&icon);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#2d5688"));
        p.drawRoundedRect(icon.rect(), 10, 10);
        QVector<QPointF> pts = {{10, 23}, {21, 10}, {31, 26}};
        p.setPen(QPen(QColor("#9fcaff"), 2));
        p.drawPolyline(pts);
        p.drawLine(pts.first(), pts.last());
        p.setBrush(QColor("#eaf5ff"));
        for (auto pt : pts)
            p.drawEllipse(pt, 3, 3);
    }
    window.setWindowIcon(QIcon(icon));
    auto *logo = new QLabel;
    logo->setPixmap(icon);
    header->addWidget(logo);
    auto *brand = new QLabel("GraphLab");
    brand->setObjectName("brand");
    header->addWidget(brand);
    header->addStretch();
    auto *toggle = new QPushButton("Светлая тема");
    toggle->setCheckable(true);
    header->addWidget(toggle);
    QObject::connect(toggle, &QPushButton::toggled, [toggle](bool on) {
        theme(on);
        toggle->setText(on ? "Тёмная тема" : "Светлая тема");
    });
    root->addWidget(mast);
    auto *tabs = new QTabWidget;
    root->addWidget(tabs);
    Workspace *time = new TimeoutWorkspace;
    Workspace *graph = new GraphWorkspace;
    tabs->addTab(time, "Анализ тайм-аутов");
    tabs->addTab(graph, "Графы и алгоритмы");
    tabs->addTab(new BenchPage, "Бенчмарки");
    QObject::connect(tabs, &QTabWidget::currentChanged, [=](int i) {
        if (i < 2)
            QTimer::singleShot(0, i ? graph : time, [=] { (i ? graph : time)->fit(); });
    });
    window.resize(QSize(1360, 820).boundedTo(app.primaryScreen()->availableGeometry().size()));
    window.show();
    auto args = app.arguments();
    if (args.size() == 3 && args[1] == "--screenshots") {
        window.resize(1360, 820);
        QTimer::singleShot(150, &window, [&] {
            for (int shot = 0; shot < 5; ++shot) {
                int i = shot < 3 ? shot : shot - 3;
                tabs->setCurrentIndex(i);
                if (shot >= 3)
                    (i ? graph : time)->showExample(2);
                app.processEvents();
                if (i == 0)
                    time->fit();
                if (i == 1)
                    graph->fit();
                app.processEvents();
                if (!window.grab().save(
                        args[2] + "/" +
                        QStringList{"timeouts", "graphs", "benchmarks", "platform", "transit"}[shot] +
                        ".png")) {
                    app.exit(1);
                    return;
                }
            }
            app.quit();
        });
    }
    return app.exec();
}
