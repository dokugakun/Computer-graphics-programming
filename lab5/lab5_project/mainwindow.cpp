#include "mainwindow.h"
#include "clipcanvas.h"
#include "lineclipper.h"
#include "benchmarkchartwidget.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QTextEdit>
#include <QVBoxLayout>
#include <chrono>
#include <fstream>
#include <random>
#include <cmath>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    buildUi();
    onModeChanged(0);
}

void MainWindow::buildUi()
{
    setWindowTitle("ЛР №5 (Вариант 11) — Отсечение отрезков, многоугольников и Quadtree");
    resize(1200, 760);

    auto *central = new QWidget(this);
    setCentralWidget(central);
    auto *rootLayout = new QVBoxLayout(central);

    auto *tabs = new QTabWidget(central);
    rootLayout->addWidget(tabs);

    // ===== Вкладка 1: Интерактивная визуализация =====
    auto *tabVis = new QWidget(tabs);
    auto *visLayout = new QHBoxLayout(tabVis);

    auto *panel = new QFrame(tabVis);
    panel->setMinimumWidth(300);
    panel->setMaximumWidth(320);
    panel->setFrameShape(QFrame::StyledPanel);
    auto *pLayout = new QVBoxLayout(panel);

    pLayout->addWidget(new QLabel("Режим работы:", panel));
    m_modeCombo = new QComboBox(panel);
    m_modeCombo->addItems({
        "1. Отрезки (Лианг-Барски / Сазерленд-Коэн)",
        "2. Многоугольники (Уайлер-Атертон)",
        "3. Big Data (500 000+ отрезков + Quadtree)"
    });
    pLayout->addWidget(m_modeCombo);

    pLayout->addWidget(new QLabel("Алгоритм для отрезков:", panel));
    m_lineAlgoCombo = new QComboBox(panel);
    m_lineAlgoCombo->addItems({
        "Лианг-Барски (вариант 11, параметрический)",
        "Сазерленд-Коэн (структурный)"
    });
    pLayout->addWidget(m_lineAlgoCombo);

    pLayout->addWidget(new QLabel("Тестовая сцена / Corner Cases:", panel));
    m_presetCombo = new QComboBox(panel);
    pLayout->addWidget(m_presetCombo);

    m_aabbCheck = new QCheckBox("Быстрый AABB пре-фильтр (битовые маски)", panel);
    m_aabbCheck->setChecked(true);
    pLayout->addWidget(m_aabbCheck);

    m_showTreeCheck = new QCheckBox("Отображать сетку Quadtree", panel);
    m_showTreeCheck->setChecked(true);
    pLayout->addWidget(m_showTreeCheck);

    m_loadFileBtn = new QPushButton("Загрузить отрезки из файла (.txt)", panel);
    pLayout->addWidget(m_loadFileBtn);

    auto *bigForm = new QFormLayout();
    m_bigCountSpin = new QSpinBox(panel);
    m_bigCountSpin->setRange(10000, 1000000);
    m_bigCountSpin->setSingleStep(50000);
    m_bigCountSpin->setValue(500000);

    m_treeDepthSpin = new QSpinBox(panel);
    m_treeDepthSpin->setRange(1, 10);
    m_treeDepthSpin->setValue(7);

    bigForm->addRow("Отрезков (Big Data):", m_bigCountSpin);
    bigForm->addRow("Глубина Quadtree:", m_treeDepthSpin);
    pLayout->addLayout(bigForm);

    m_genBigDataBtn = new QPushButton("Сгенерировать базу и построить Quadtree", panel);
    pLayout->addWidget(m_genBigDataBtn);

    auto *hintLabel = new QLabel(
        "Управление:\n"
        "• ЛКМ внутри окна — перемещение окна\n"
        "• ЛКМ за синие углы — изменение размера\n"
        "• ПКМ / ЛКМ снаружи — панорамирование\n"
        "• Колёсико мыши — масштаб", panel);
    hintLabel->setStyleSheet("color: #555; font-size: 11px;");
    hintLabel->setWordWrap(true);
    pLayout->addWidget(hintLabel);

    m_statsLabel = new QLabel("Готово", panel);
    m_statsLabel->setFrameShape(QFrame::Box);
    m_statsLabel->setMargin(6);
    m_statsLabel->setWordWrap(true);
    pLayout->addWidget(m_statsLabel);

    pLayout->addStretch(1);

    m_canvas = new ClipCanvas(tabVis);
    visLayout->addWidget(panel);
    visLayout->addWidget(m_canvas, 1);
    tabs->addTab(tabVis, "Визуализация");

    // ===== Вкладка 2: Бенчмарк и графики =====
    auto *tabBench = new QWidget(tabs);
    auto *bLayout = new QVBoxLayout(tabBench);

    m_runBenchBtn = new QPushButton(
        "Запустить полный бенчмарк (500 000 отрезков: операции, глубина Quadtree, плотность)", tabBench);
    bLayout->addWidget(m_runBenchBtn);

    m_benchLog = new QTextEdit(tabBench);
    m_benchLog->setReadOnly(true);
    m_benchLog->setMaximumHeight(190);
    bLayout->addWidget(m_benchLog);

    auto *chartsLayout = new QHBoxLayout();
    m_depthChart = new BenchmarkChartWidget(tabBench);
    m_densityChart = new BenchmarkChartWidget(tabBench);
    chartsLayout->addWidget(m_depthChart, 1);
    chartsLayout->addWidget(m_densityChart, 1);
    bLayout->addLayout(chartsLayout, 1);

    tabs->addTab(tabBench, "Бенчмарк и аналитика");

    // Сигналы и слоты
    connect(m_modeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onModeChanged);
    connect(m_lineAlgoCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onLineAlgoChanged);
    connect(m_presetCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onPresetChanged);
    connect(m_aabbCheck, &QCheckBox::toggled, m_canvas, &ClipCanvas::setUseAABB);
    connect(m_showTreeCheck, &QCheckBox::toggled, m_canvas, &ClipCanvas::setShowQuadtreeGrid);
    connect(m_loadFileBtn, &QPushButton::clicked, this, &MainWindow::onLoadFileClicked);
    connect(m_genBigDataBtn, &QPushButton::clicked, this, &MainWindow::onGenerateBigDataClicked);
    connect(m_canvas, &ClipCanvas::statsUpdated, m_statsLabel, &QLabel::setText);
    connect(m_runBenchBtn, &QPushButton::clicked, this, &MainWindow::onRunBenchmarkClicked);
}

void MainWindow::onModeChanged(int index)
{
    m_presetCombo->blockSignals(true);
    m_presetCombo->clear();

    if (index == 0)
    {
        m_presetCombo->addItems({
            "Базовый набор отрезков",
            "Corner Cases (границы + точки в вершинах)"
        });
        m_presetCombo->blockSignals(false);
        m_canvas->setMode(ClipCanvas::ModeSegments);
        m_canvas->resetView(4.0);
        applySegmentPreset(0);
    }
    else if (index == 1)
    {
        m_presetCombo->addItems({
            "Вогнутая U-форма (распад на 2 части)",
            "Corner Case (рёбра через вершины окна)",
            "Многоугольник с дырой (отсечение окном)",
            "Отсекатель с дырой (появление внутренней дыры)",
            "Выпуклый многоугольник (вариант 11)"
        });
        m_presetCombo->blockSignals(false);
        m_canvas->setMode(ClipCanvas::ModePolygons);
        m_canvas->resetView(4.0);
        applyPolygonPreset(0);
    }
    else
    {
        m_presetCombo->addItems({"Случайные отрезки в [-1000, 1000]"});
        m_presetCombo->blockSignals(false);
        m_canvas->setMode(ClipCanvas::ModeBigData);
        m_canvas->resetView(0.32);
        if (m_bigSegments.empty())
        {
            generateBigData(m_bigCountSpin->value(), m_treeDepthSpin->value());
        }
    }
}

void MainWindow::onLineAlgoChanged(int index)
{
    m_canvas->setLineAlgo(index == 0 ? ClipCanvas::AlgoLiangBarsky : ClipCanvas::AlgoSutherlandCohen);
}

void MainWindow::onPresetChanged(int index)
{
    if (m_modeCombo->currentIndex() == 0) applySegmentPreset(index);
    else if (m_modeCombo->currentIndex() == 1) applyPolygonPreset(index);
}

void MainWindow::applySegmentPreset(int presetIdx)
{
    Geom::Rect2D win{-40.0, -30.0, 40.0, 30.0};
    std::vector<Geom::Segment2D> segs;

    if (presetIdx == 0)
    {
        segs = {
            {-70, -50, 70, 50},
            {-60, 20, 60, -10},
            {-20, -20, 20, 20},
            {-80, 45, 80, 45},
            {10, -60, 10, 60},
            {-55, -10, -10, 55},
            {45, -40, 80, 35}
        };
    }
    else // Вырожденные случаи (Corner Cases)
    {
        segs = {
            // 1. Отрезки строго на границах окна
            {-40.0, -30.0, 40.0, -30.0},
            {40.0, -50.0, 40.0, 50.0},
            {-60.0, 30.0, 20.0, 30.0},
            // 2. Отрезки нулевой длины (точки) ровно в вершинах окна
            {-40.0, -30.0, -40.0, -30.0},
            {40.0, 30.0, 40.0, 30.0},
            // 3. Отрезок строго через две противоположные вершины
            {-80.0, -60.0, 80.0, 60.0},
            // 4. Касание ровно одной вершины снаружи
            {20.0, 50.0, 60.0, 10.0}
        };
    }
    m_canvas->setSegmentsAndWindow(segs, win);
}

void MainWindow::applyPolygonPreset(int presetIdx)
{
    Geom::Polygon2D subj, clip;
    bool useRect = true;

    if (presetIdx == 0)
    {
        // Вогнутый U-образный многоугольник, распадающийся на 2 изолированные части
        subj = {{
            {-60, -50}, {60, -50}, {60, 50}, {25, 50},
            {25, -15}, {-25, -15}, {-25, 50}, {-60, 50}
        }};
    }
    else if (presetIdx == 1)
    {
        // Corner Case: рёбра ромба/звезды проходят строго через вершины окна (-40,-30), (40,30)
        subj = {{
            {0, -60}, {80, 0}, {0, 60}, {-80, 0}
        }};
    }
    else if (presetIdx == 2)
    {
        // Многоугольник с внутренней дырой (внешний CCW, дыра CW)
        subj = {
            {{-65, -45}, {65, -45}, {65, 45}, {-65, 45}},
            {{-20, -15}, {-20, 15}, {20, 15}, {20, -15}}
        };
    }
    else if (presetIdx == 3)
    {
        // Фиксированный отсекатель с дырой (формирует дыру внутри результата)
        useRect = false;
        subj = {{
            {-70, -50}, {70, -50}, {70, 50}, {-70, 50}
        }};
        clip = {
            {{-50, -40}, {50, -40}, {50, 40}, {-50, 40}},
            {{-18, -18}, {-18, 18}, {18, 18}, {18, -18}}
        };
    }
    else
    {
        // Выпуклый шестиугольник (вариант 11)
        subj = {{
            {-55, -20}, {-10, -55}, {55, -30}, {60, 25}, {10, 55}, {-50, 35}
        }};
    }

    m_canvas->setPolygonScene(subj, clip, useRect);
}

void MainWindow::onLoadFileClicked()
{
    QString path = QFileDialog::getOpenFileName(this, "Открыть файл с отрезками", "", "Text Files (*.txt);;All Files (*)");
    if (path.isEmpty()) return;

    std::ifstream in(path.toStdString());
    if (!in.is_open())
    {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть файл.");
        return;
    }

    int n = 0;
    in >> n;
    if (!in || n < 0)
    {
        QMessageBox::warning(this, "Ошибка", "Некорректный формат файла.");
        return;
    }

    std::vector<Geom::Segment2D> segs;
    segs.reserve(n);
    for (int i = 0; i < n; ++i)
    {
        double x1, y1, x2, y2;
        if (!(in >> x1 >> y1 >> x2 >> y2)) break;
        segs.emplace_back(x1, y1, x2, y2);
    }

    Geom::Rect2D win{-40, -30, 40, 30};
    double xmin, ymin, xmax, ymax;
    if (in >> xmin >> ymin >> xmax >> ymax)
    {
        win = {std::min(xmin, xmax), std::min(ymin, ymax),
               std::max(xmin, xmax), std::max(ymin, ymax)};
    }

    m_modeCombo->setCurrentIndex(0);
    m_canvas->setSegmentsAndWindow(segs, win);
}

void MainWindow::generateBigData(int count, int depth)
{
    m_statsLabel->setText("Генерация 500 000+ отрезков и построение Quadtree...");
    QApplication::processEvents();

    std::mt19937 rng(42);
    std::uniform_real_distribution<double> posDist(-960.0, 960.0);
    std::uniform_real_distribution<double> angleDist(0.0, 2.0 * Geom::PI);
    std::uniform_real_distribution<double> lenDist(5.0, 55.0);

    m_bigSegments.clear();
    m_bigSegments.reserve(count);
    for (int i = 0; i < count; ++i)
    {
        double x1 = posDist(rng);
        double y1 = posDist(rng);
        double a = angleDist(rng);
        double l = lenDist(rng);
        m_bigSegments.emplace_back(x1, y1, x1 + l * std::cos(a), y1 + l * std::sin(a));
    }

    auto t0 = std::chrono::steady_clock::now();
    m_quadtree.build(m_bigSegments, m_worldBounds, depth, 48);
    auto t1 = std::chrono::steady_clock::now();
    double buildMs = std::chrono::duration<double, std::milli>(t1 - t0).count();

    m_canvas->setBigDataScene(&m_bigSegments, &m_quadtree, {-150.0, -120.0, 150.0, 120.0});
    m_statsLabel->setText(QString("Quadtree построен за %1 мс (узлов: %2)")
                              .arg(buildMs, 0, 'f', 1)
                              .arg(m_quadtree.nodes().size()));
}

void MainWindow::onGenerateBigDataClicked()
{
    m_modeCombo->setCurrentIndex(2);
    generateBigData(m_bigCountSpin->value(), m_treeDepthSpin->value());
}

void MainWindow::onRunBenchmarkClicked()
{
    m_runBenchBtn->setEnabled(false);
    m_benchLog->setPlainText("Выполняется стресс-тестирование (500 000 отрезков)...");
    QApplication::processEvents();

    const int N = 500000;
    if (static_cast<int>(m_bigSegments.size()) != N)
    {
        generateBigData(N, 7);
    }

    Geom::Rect2D testWin{-150.0, -120.0, 150.0, 120.0};

    // 1. Сравнение Лианга-Барски и Сазерленда-Коэна на 500 000 отрезков (полный перебор)
    auto measureBrute = [&](bool useLB, bool useAABB, Geom::OpStats &st) {
        auto t0 = std::chrono::steady_clock::now();
        Geom::Segment2D out;
        for (const auto &s : m_bigSegments)
        {
            if (useLB) LineClipper::clipLiangBarsky(s, testWin, out, st, useAABB);
            else LineClipper::clipSutherlandCohen(s, testWin, out, st, useAABB);
        }
        auto t1 = std::chrono::steady_clock::now();
        st.elapsedMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
    };

    Geom::OpStats lbNoAABB, scNoAABB, lbAABB, scAABB;
    measureBrute(true, false, lbNoAABB);
    measureBrute(false, false, scNoAABB);
    measureBrute(true, true, lbAABB);
    measureBrute(false, true, scAABB);

    // 2. График 1: зависимость времени отсечения от глубины Quadtree (1..9)
    ChartSeries depthQT{"Quadtree + Лианг-Барски", QColor(20, 150, 60), {}};
    ChartSeries depthBrute{"Полный перебор + AABB", QColor(220, 60, 60), {}};

    std::vector<int> candidates;
    for (int d = 1; d <= 9; ++d)
    {
        Quadtree qt;
        qt.build(m_bigSegments, m_worldBounds, d, 48);

        uint32_t visited = 0;
        Geom::OpStats stQT;
        Geom::Segment2D out;
        auto t0 = std::chrono::steady_clock::now();
        qt.query(testWin, candidates, visited);
        for (int idx : candidates)
        {
            LineClipper::clipLiangBarsky(m_bigSegments[idx], testWin, out, stQT, true);
        }
        auto t1 = std::chrono::steady_clock::now();
        double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

        depthQT.points.append(QPointF(d, ms));
        depthBrute.points.append(QPointF(d, lbAABB.elapsedMs));
    }

    // 3. График 2: зависимость времени отсечения от плотности данных (100k..500k отрезков)
    ChartSeries densQT{"Quadtree (глубина 7)", QColor(20, 150, 60), {}};
    ChartSeries densBrute{"Полный перебор + AABB", QColor(220, 60, 60), {}};

    std::vector<int> counts = {100000, 200000, 300000, 400000, 500000};
    for (int cnt : counts)
    {
        std::vector<Geom::Segment2D> subset(m_bigSegments.begin(), m_bigSegments.begin() + cnt);
        Quadtree qt;
        qt.build(subset, m_worldBounds, 7, 48);

        Geom::OpStats stB, stQ;
        Geom::Segment2D out;

        auto tb0 = std::chrono::steady_clock::now();
        for (const auto &s : subset) LineClipper::clipLiangBarsky(s, testWin, out, stB, true);
        auto tb1 = std::chrono::steady_clock::now();
        double msB = std::chrono::duration<double, std::milli>(tb1 - tb0).count();

        uint32_t vis = 0;
        auto tq0 = std::chrono::steady_clock::now();
        qt.query(testWin, candidates, vis);
        for (int idx : candidates) LineClipper::clipLiangBarsky(subset[idx], testWin, out, stQ, true);
        auto tq1 = std::chrono::steady_clock::now();
        double msQ = std::chrono::duration<double, std::milli>(tq1 - tq0).count();

        densBrute.points.append(QPointF(cnt / 1000.0, msB));
        densQT.points.append(QPointF(cnt / 1000.0, msQ));
    }

    m_depthChart->setChartData(
        "Время отсечения от глубины Quadtree (500 000 отр.)",
        "Глубина дерева (maxDepth)",
        "Время (мс)",
        {depthQT, depthBrute});

    m_densityChart->setChartData(
        "Время отсечения от плотности данных (окно 300x240)",
        "Количество отрезков (тыс.)",
        "Время (мс)",
        {densQT, densBrute});

    QString log = QString(
                      "=== Сравнение на 500 000 отрезков (окно 300x240) ===\n"
                      "Без AABB пре-фильтра:\n"
                      "  • Лианг-Барски (вар. 11): %1 мс | умн: %2 | дел: %3 | видимых: %4\n"
                      "  • Сазерленд-Коэн:         %5 мс | умн: %6 | дел: %7 | видимых: %8\n"
                      "С битовым AABB пре-фильтром (отброшено %9 отрезков):\n"
                      "  • Лианг-Барски + AABB:    %10 мс | умн: %11 | дел: %12\n"
                      "  • Сазерленд-Коэн + AABB:  %13 мс | умн: %14 | дел: %15\n"
                      "С пространственным индексом Quadtree (глубина 7):\n"
                      "  • Quadtree + Лианг-Барски: %16 мс (ускорение в %17 раз относительно полного перебора)")
                      .arg(lbNoAABB.elapsedMs, 0, 'f', 2).arg(lbNoAABB.multiplications).arg(lbNoAABB.divisions).arg(lbNoAABB.visibleSegments)
                      .arg(scNoAABB.elapsedMs, 0, 'f', 2).arg(scNoAABB.multiplications).arg(scNoAABB.divisions).arg(scNoAABB.visibleSegments)
                      .arg(lbAABB.rejectedByAABB)
                      .arg(lbAABB.elapsedMs, 0, 'f', 2).arg(lbAABB.multiplications).arg(lbAABB.divisions)
                      .arg(scAABB.elapsedMs, 0, 'f', 2).arg(scAABB.multiplications).arg(scAABB.divisions)
                      .arg(densQT.points.last().y(), 0, 'f', 2)
                      .arg(lbAABB.elapsedMs / std::max(0.001, densQT.points.last().y()), 0, 'f', 1);

    m_benchLog->setPlainText(log);
    m_runBenchBtn->setEnabled(true);
}