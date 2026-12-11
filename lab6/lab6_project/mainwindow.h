#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "mesh3d.h"

class QComboBox;
class QSpinBox;
class QDoubleSpinBox;
class QCheckBox;
class QPushButton;
class QLabel;
class QTableWidget;
class ViewportWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

private slots:
    void onGenerateClicked();
    void onObjectTypeChanged(int index);
    void onTransformChanged();
    void onResetTransformsClicked();

private:
    void buildUi();
    Math3D::Mat4 buildModelMatrix() const;
    void updateMatrixTable(const Math3D::Mat4 &M);
    void updateAllViews();

    Mesh3D m_mesh;
    GearParams m_gearParams;

    QComboBox *m_objCombo = nullptr;
    QSpinBox *m_seedSpin = nullptr;
    QPushButton *m_genBtn = nullptr;
    QLabel *m_paramsLabel = nullptr;

    QComboBox *m_renderModeCombo = nullptr;
    QCheckBox *m_bfcCheck = nullptr;
    QCheckBox *m_wireOverlayCheck = nullptr;

    QDoubleSpinBox *m_tx = nullptr, *m_ty = nullptr, *m_tz = nullptr;
    QDoubleSpinBox *m_sx = nullptr, *m_sy = nullptr, *m_sz = nullptr;
    QDoubleSpinBox *m_rx = nullptr, *m_ry = nullptr, *m_rz = nullptr;

    QDoubleSpinBox *m_p1x = nullptr, *m_p1y = nullptr, *m_p1z = nullptr;
    QDoubleSpinBox *m_p2x = nullptr, *m_p2y = nullptr, *m_p2z = nullptr;
    QDoubleSpinBox *m_arbAngle = nullptr;

    QDoubleSpinBox *m_lx = nullptr, *m_ly = nullptr, *m_lz = nullptr;

    QPushButton *m_resetBtn = nullptr;
    QLabel *m_diagLabel = nullptr;
    QTableWidget *m_matrixTable = nullptr;

    ViewportWidget *m_viewPersp = nullptr;
    ViewportWidget *m_viewXY = nullptr;
    ViewportWidget *m_viewXZ = nullptr;
    ViewportWidget *m_viewYZ = nullptr;
};

#endif // MAINWINDOW_H