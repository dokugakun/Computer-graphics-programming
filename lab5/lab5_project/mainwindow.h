#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <vector>
#include "geometry.h"
#include "quadtree.h"

class QComboBox;
class QCheckBox;
class QSpinBox;
class QPushButton;
class QLabel;
class QTextEdit;
class ClipCanvas;
class BenchmarkChartWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

private slots:
    void onModeChanged(int index);
    void onLineAlgoChanged(int index);
    void onPresetChanged(int index);
    void onLoadFileClicked();
    void onGenerateBigDataClicked();
    void onRunBenchmarkClicked();

private:
    void buildUi();
    void applySegmentPreset(int presetIdx);
    void applyPolygonPreset(int presetIdx);
    void generateBigData(int count, int depth);

    std::vector<Geom::Segment2D> m_bigSegments;
    Quadtree m_quadtree;
    Geom::Rect2D m_worldBounds{-1000.0, -1000.0, 1000.0, 1000.0};

    QComboBox *m_modeCombo = nullptr;
    QComboBox *m_lineAlgoCombo = nullptr;
    QComboBox *m_presetCombo = nullptr;
    QCheckBox *m_aabbCheck = nullptr;
    QCheckBox *m_showTreeCheck = nullptr;
    QSpinBox *m_bigCountSpin = nullptr;
    QSpinBox *m_treeDepthSpin = nullptr;
    QPushButton *m_loadFileBtn = nullptr;
    QPushButton *m_genBigDataBtn = nullptr;
    QLabel *m_statsLabel = nullptr;
    ClipCanvas *m_canvas = nullptr;

    QPushButton *m_runBenchBtn = nullptr;
    QTextEdit *m_benchLog = nullptr;
    BenchmarkChartWidget *m_depthChart = nullptr;
    BenchmarkChartWidget *m_densityChart = nullptr;
};

#endif // MAINWINDOW_H