#ifndef VIEWPORTWIDGET_H
#define VIEWPORTWIDGET_H

#include <QWidget>
#include <QImage>
#include <vector>
#include "mesh3d.h"

class ViewportWidget : public QWidget
{
    Q_OBJECT
public:
    enum ViewType { Perspective = 0, OrthoXY = 1, OrthoXZ = 2, OrthoYZ = 3 };

    explicit ViewportWidget(ViewType type, QWidget *parent = nullptr);

    void setScene(const Mesh3D *mesh,
                  const Math3D::Mat4 &modelMatrix,
                  const Math3D::Vec3 &axisP1,
                  const Math3D::Vec3 &axisP2,
                  const Math3D::Vec3 &lightPos,
                  bool solidMode,
                  bool backfaceCulling,
                  bool showWireframeOverlay);

    void resetCamera();

protected:
    void paintEvent(QPaintEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    void renderPerspective(QPainter &painter);
    void renderOrtho(QPainter &painter);
    void rasterizeTriangleZBuf(QImage &img,
                               std::vector<float> &zbuf,
                               const Math3D::Vec3 &s0,
                               const Math3D::Vec3 &s1,
                               const Math3D::Vec3 &s2,
                               QRgb color);

    ViewType m_type;
    const Mesh3D *m_mesh = nullptr;
    Math3D::Mat4 m_model;
    Math3D::Vec3 m_axisP1{0, 0, 0};
    Math3D::Vec3 m_axisP2{0, 100, 0};
    Math3D::Vec3 m_lightPos{220, 220, 260};
    bool m_solidMode = true;
    bool m_backfaceCulling = true;
    bool m_wireOverlay = false;

    // Параметры орбитальной камеры (для Perspective)
    double m_camYawDeg = 35.0;
    double m_camPitchDeg = 22.0;
    double m_camDist = 360.0;
    double m_fovDeg = 48.0;

    bool m_dragging = false;
    QPoint m_lastMouse;
};

#endif // VIEWPORTWIDGET_H