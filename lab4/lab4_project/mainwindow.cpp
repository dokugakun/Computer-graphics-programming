#include "mainwindow.h"
#include "gridpainter.h"
#include "benchmarkchartwidget.h"
#include "rasterengine.h"
#include "benchmarkengine.h"

#include <QApplication>
#include <QComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QStatusBar>
#include <QTabWidget>
#include <QTextEdit>
#include <QVBoxLayout>
#include <chrono>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    m_grid(201, 201) // Логические координаты от -100 до +100
{
    buildUi();

    m_gridPainter->setGrid(&m_grid);
    m_gridPainter->setCellSize(m_zoomSlider->value());

    connect(m_drawButton, &QPushButton::clicked, this, &MainWindow::onDrawClicked);
    connect(m_clearButton, &QPushButton::clicked, this, &MainWindow::onClearClicked);
    connect(m_zoomSlider, &QSlider::valueChanged, this, &MainWindow::onZoomSliderChanged);
    connect(m_gridPainter, &GridPainter::zoomChanged, m_zoomSlider, &QSlider::setValue);
    connect(m_gridPainter, &GridPainter::hoveredCellChanged, this, &MainWindow::onHoveredCellChanged);
    connect(m_runBenchmarkButton, &QPushButton::clicked, this, &MainWindow::onRunBenchmarkClicked);

    onDrawClicked();
}

void MainWindow::buildUi()
{
    setWindowTitle("ЛР №4 — Базовые растровые алгоритмы");
    resize(1100, 720);

    auto *central = new QWidget(this);
    setCentralWidget(central);

    auto *rootLayout = new QVBoxLayout(central);
    auto *tabWidget = new QTabWidget(central);
    rootLayout->addWidget(tabWidget);

    // ===== Вкладка 1: Визуализация =====
    auto *tabVis = new QWidget(tabWidget);
    auto *visLayout = new QHBoxLayout(tabVis);

    auto *controlPanel = new QFrame(tabVis);
    controlPanel->setMinimumWidth(270);
    controlPanel->setMaximumWidth(285);
    controlPanel->setFrameShape(QFrame::StyledPanel);

    auto *controlLayout = new QVBoxLayout(controlPanel);

    controlLayout->addWidget(new QLabel("Алгоритм растеризации:", controlPanel));
    m_algoCombo = new QComboBox(controlPanel);
    m_algoCombo->addItems({
        "1. Пошаговый алгоритм (отрезок)",
        "2. Алгоритм ЦДА (отрезок)",
        "3. Алгоритм Брезенхема (отрезок, 8 октантов)",
        "4. Алгоритм Брезенхема (окружность)",
        "5. Алгоритм Ву (сглаженный отрезок)",
        "6. Алгоритм Кастла-Питвея (отрезок)",
        "7. Алгоритм Кастла-Питвея (эллипс / кривая)"
    });
    controlLayout->addWidget(m_algoCombo);

    auto makeSpin = [controlPanel](int minVal, int maxVal, int defaultVal) {
        auto *spin = new QSpinBox(controlPanel);
        spin->setRange(minVal, maxVal);
        spin->setValue(defaultVal);
        return spin;
    };

    m_x1Spin = makeSpin(-100, 100, -15);
    m_y1Spin = makeSpin(-100, 100, -10);
    m_x2Spin = makeSpin(-100, 100, 20);
    m_y2Spin = makeSpin(-100, 100, 8);
    m_rxSpin = makeSpin(0, 100, 15);
    m_rySpin = makeSpin(0, 100, 9);

    auto *paramsForm = new QFormLayout();
    paramsForm->addRow("X1 (или центр X):", m_x1Spin);
    paramsForm->addRow("Y1 (или центр Y):", m_y1Spin);
    paramsForm->addRow("X2:", m_x2Spin);
    paramsForm->addRow("Y2:", m_y2Spin);
    paramsForm->addRow("Радиус R (полуось a):", m_rxSpin);
    paramsForm->addRow("Полуось b (эллипс):", m_rySpin);
    controlLayout->addLayout(paramsForm);

    m_drawButton = new QPushButton("Нарисовать", controlPanel);
    m_clearButton = new QPushButton("Очистить растр", controlPanel);
    controlLayout->addWidget(m_drawButton);
    controlLayout->addWidget(m_clearButton);

    controlLayout->addWidget(new QLabel("Масштаб (пикс./клетка):", controlPanel));
    m_zoomSlider = new QSlider(Qt::Horizontal, controlPanel);
    m_zoomSlider->setRange(4, 60);
    m_zoomSlider->setValue(20);
    controlLayout->addWidget(m_zoomSlider);

    m_infoLabel = new QLabel("Готово", controlPanel);
    m_infoLabel->setWordWrap(true);
    controlLayout->addWidget(m_infoLabel);

    controlLayout->addStretch(1);

    m_gridPainter = new GridPainter(tabVis);
    m_gridPainter->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    visLayout->addWidget(controlPanel);
    visLayout->addWidget(m_gridPainter, 1);

    tabWidget->addTab(tabVis, "Визуализация");

    // ===== Вкладка 2: Бенчмарк =====
    auto *tabBench = new QWidget(tabWidget);
    auto *benchLayout = new QVBoxLayout(tabBench);

    m_runBenchmarkButton = new QPushButton(
        "Запустить бенчмарк (100 000 отрезков + 50 000 окружностей)", tabBench);
    m_benchmarkStatusLabel = new QLabel("Нажмите кнопку для запуска тестирования", tabBench);

    m_benchmarkLog = new QTextEdit(tabBench);
    m_benchmarkLog->setReadOnly(true);
    m_benchmarkLog->setMaximumHeight(160);

    auto *chartsLayout = new QHBoxLayout();
    m_countChartWidget = new BenchmarkChartWidget(tabBench);
    m_lengthChartWidget = new BenchmarkChartWidget(tabBench);
    m_countChartWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_lengthChartWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    chartsLayout->addWidget(m_countChartWidget, 1);
    chartsLayout->addWidget(m_lengthChartWidget, 1);

    benchLayout->addWidget(m_runBenchmarkButton);
    benchLayout->addWidget(m_benchmarkStatusLabel);
    benchLayout->addWidget(m_benchmarkLog);
    benchLayout->addLayout(chartsLayout, 1);

    tabWidget->addTab(tabBench, "Бенчмарк (Стресс-тест)");

    statusBar()->showMessage("Готово");
}

void MainWindow::onDrawClicked()
{
    int x1 = m_x1Spin->value();
    int y1 = m_y1Spin->value();
    int x2 = m_x2Spin->value();
    int y2 = m_y2Spin->value();
    int rx = m_rxSpin->value();
    int ry = m_rySpin->value();
    int idx = m_algoCombo->currentIndex();

    auto t0 = std::chrono::steady_clock::now();
    switch (idx)
    {
    case 0: RasterEngine::stepByStepLine(x1, y1, x2, y2, m_grid); break;
    case 1: RasterEngine::ddaLine(x1, y1, x2, y2, m_grid); break;
    case 2: RasterEngine::bresenhamLine(x1, y1, x2, y2, m_grid); break;
    case 3: RasterEngine::bresenhamCircle(x1, y1, rx, m_grid); break;
    case 4: RasterEngine::wuLine(x1, y1, x2, y2, m_grid); break;
    case 5: RasterEngine::castlePitewayLine(x1, y1, x2, y2, m_grid); break;
    case 6: RasterEngine::castlePitewayEllipse(x1, y1, rx, ry, m_grid); break;
    }
    auto t1 = std::chrono::steady_clock::now();
    double us = std::chrono::duration<double, std::micro>(t1 - t0).count();

    m_gridPainter->update();
    m_infoLabel->setText(QString("Время растеризации: %1 мкс\nЗакрашено пикселей: %2")
                             .arg(us, 0, 'f', 2)
                             .arg(m_grid.filledPixelCount()));
}

void MainWindow::onClearClicked()
{
    m_grid.clear();
    m_gridPainter->update();
    m_infoLabel->setText("Виртуальный растр очищен.");
}

void MainWindow::onZoomSliderChanged(int value)
{
    m_gridPainter->setCellSize(value);
}

void MainWindow::onHoveredCellChanged(int x, int y, double intensity)
{
    statusBar()->showMessage(
        QString("Ячейка: (%1, %2) | Интенсивность (Alpha): %3 | Привязка: [%1, %4] x [%2, %5]")
            .arg(x).arg(y)
            .arg(intensity, 0, 'f', 2)
            .arg(x + 1).arg(y + 1));
}

void MainWindow::onRunBenchmarkClicked()
{
    m_runBenchmarkButton->setEnabled(false);
    m_benchmarkStatusLabel->setText("Выполняется стресс-тест (100 000 отрезков + 50 000 окружностей)...");
    QApplication::processEvents();

    BenchmarkReport report = BenchmarkEngine::runFullBenchmark();

    m_benchmarkLog->setPlainText(report.summaryText);
    m_countChartWidget->setChartData(
        "Время от количества примитивов",
        "Количество примитивов (шт.)",
        "Время (мс)",
        report.countSeries);
    m_lengthChartWidget->setChartData(
        "Время от длины отрезка (20 000 шт.)",
        "Длина отрезка (пикс.)",
        "Время (мс)",
        report.lengthSeries);

    m_benchmarkStatusLabel->setText("Бенчмарк успешно завершен.");
    m_runBenchmarkButton->setEnabled(true);
}