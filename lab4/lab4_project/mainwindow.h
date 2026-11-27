#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "virtualgrid.h"

class QComboBox;
class QSpinBox;
class QPushButton;
class QSlider;
class QLabel;
class QTextEdit;
class GridPainter;
class BenchmarkChartWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

private slots:
    void onDrawClicked();
    void onClearClicked();
    void onZoomSliderChanged(int value);
    void onHoveredCellChanged(int x, int y, double intensity);
    void onRunBenchmarkClicked();

private:
    void buildUi();

    VirtualGrid m_grid;

    QComboBox *m_algoCombo = nullptr;
    QSpinBox *m_x1Spin = nullptr;
    QSpinBox *m_y1Spin = nullptr;
    QSpinBox *m_x2Spin = nullptr;
    QSpinBox *m_y2Spin = nullptr;
    QSpinBox *m_rxSpin = nullptr;
    QSpinBox *m_rySpin = nullptr;
    QPushButton *m_drawButton = nullptr;
    QPushButton *m_clearButton = nullptr;
    QSlider *m_zoomSlider = nullptr;
    QLabel *m_infoLabel = nullptr;
    GridPainter *m_gridPainter = nullptr;

    QPushButton *m_runBenchmarkButton = nullptr;
    QLabel *m_benchmarkStatusLabel = nullptr;
    QTextEdit *m_benchmarkLog = nullptr;
    BenchmarkChartWidget *m_countChartWidget = nullptr;
    BenchmarkChartWidget *m_lengthChartWidget = nullptr;
};

#endif // MAINWINDOW_H