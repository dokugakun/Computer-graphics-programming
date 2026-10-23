#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QComboBox>
#include <QSlider>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QPushButton>
#include <QWidget>
#include "imagebuffer.h"
#include "imageprocessor.h"

class HistogramWidget : public QWidget {
    Q_OBJECT
public:
    explicit HistogramWidget(const QString& title, QWidget* parent = nullptr);
    void setHistogram(const HistogramData& data);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString m_title;
    HistogramData m_data;
    bool m_hasData = false;
};

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow() = default;

private slots:
    void onLoadImage();
    void onSaveImage();
    void onGenerateTestImage();
    void onApplyProcessing();
    void onResetImage();
    void onMethodChanged(int index);

private:
    void setupUi();
    void updateViews();

    ImageBuffer m_originalBuf;
    ImageBuffer m_processedBuf;

    QLabel* m_origImageLabel;
    QLabel* m_procImageLabel;
    QLabel* m_infoLabel;

    HistogramWidget* m_origHistWidget;
    HistogramWidget* m_procHistWidget;

    QComboBox* m_testPresetCombo;
    QComboBox* m_methodCombo;
    QComboBox* m_paddingCombo;

    QWidget* m_paramsContainer;
    QDoubleSpinBox* m_strengthSpin;
    QSpinBox* m_radiusSpin;
    QDoubleSpinBox* m_sigmaSpin;
};

#endif // MAINWINDOW_H