#include "viewportwidget.h"
#include <QPainter>
#include <QMouseEvent>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>

using namespace Math3D;

ViewportWidget::ViewportWidget(ViewType type, QWidget *parent)
    : QWidget(parent), m_type(type)
{
    setMinimumSize(260, 220);
}

void ViewportWidget::setScene(const Mesh3D *mesh,
                              const Mat4 &modelMatrix,
                              const Vec3 &axisP1,
                              const Vec3 &axisP2,
                              const Vec3 &lightPos,
                              bool solidMode,
                              bool backfaceCulling,
                              bool showWireframeOverlay)
{
    m_mesh = mesh;
    m_model = modelMatrix;
    m_axisP1 = axisP1;
    m_axisP2 = axisP2;
    m_lightPos = lightPos;
    m_solidMode = solidMode;
    m_backfaceCulling = backfaceCulling;
    m_wireOverlay = showWireframeOverlay;
    update();
}

void ViewportWidget::resetCamera()
{
    m_camYawDeg = 35.0;
    m_camPitchDeg = 22.0;
    m_camDist = 360.0;
    update();
}

void ViewportWidget::rasterizeTriangleZBuf(QImage &img,
                                           std::vector<float> &zbuf,
                                           const Vec3 &s0,
                                           const Vec3 &s1,
                                           const Vec3 &s2,
                                           QRgb color)
{
    int W = img.width();
    int H = img.height();

    int minX = std::max(0, static_cast<int>(std::floor(std::min({s0.x, s1.x, s2.x}))));
    int maxX = std::min(W - 1, static_cast<int>(std::ceil(std::max({s0.x, s1.x, s2.x}))));
    int minY = std::max(0, static_cast<int>(std::floor(std::min({s0.y, s1.y, s2.y}))));
    int maxY = std::min(H - 1, static_cast<int>(std::ceil(std::max({s0.y, s1.y, s2.y}))));

    double area = (s1.x - s0.x) * (s2.y - s0.y) - (s1.y - s0.y) * (s2.x - s0.x);
    if (std::abs(area) < 1e-6) return;
    double invArea = 1.0 / area;

    for (int y = minY; y <= maxY; ++y)
    {
        QRgb *scan = reinterpret_cast<QRgb *>(img.scanLine(y));
        double py = y + 0.5;

        for (int x = minX; x <= maxX; ++x)
        {
            double px = x + 0.5;
            double w0 = ((s1.x - px) * (s2.y - py) - (s1.y - py) * (s2.x - px)) * invArea;
            double w1 = ((s2.x - px) * (s0.y - py) - (s2.y - py) * (s0.x - px)) * invArea;
            double w2 = 1.0 - w0 - w1;

            if (w0 >= -1e-5 && w1 >= -1e-5 && w2 >= -1e-5)
            {
                float z = static_cast<float>(w0 * s0.z + w1 * s1.z + w2 * s2.z);
                if (z >= -1.0f && z <= 1.0f)
                {
                    int idx = y * W + x;
                    if (z < zbuf[idx])
                    {
                        zbuf[idx] = z;
                        scan[x] = color;
                    }
                }
            }
        }
    }
}

void ViewportWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    if (m_type == Perspective)
        renderPerspective(painter);
    else
        renderOrtho(painter);

    // Рамка и заголовок окна просмотра
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QColor(150, 150, 150));
    painter.drawRect(rect().adjusted(0, 0, -1, -1));

    QString title;
    switch (m_type)
    {
    case Perspective: title = "Перспектива (3D Камера — ЛКМ: облет, колесо: зум)"; break;
    case OrthoXY:     title = "Ортографическая проекция: Вид спереди (Oxy)"; break;
    case OrthoXZ:     title = "Ортографическая проекция: Вид сверху (Oxz)"; break;
    case OrthoYZ:     title = "Ортографическая проекция: Вид сбоку (Oyz)"; break;
    }
    painter.fillRect(6, 6, painter.fontMetrics().horizontalAdvance(title) + 12, 20, QColor(255, 255, 255, 210));
    painter.setPen(Qt::black);
    painter.drawText(12, 20, title);
}

void ViewportWidget::renderPerspective(QPainter &painter)
{
    int W = width();
    int H = height();
    if (W < 4 || H < 4) return;

    // 1. Положение орбитальной камеры и матрицы V, P (вручную)
    double yaw = m_camYawDeg * DEG2RAD;
    double pitch = m_camPitchDeg * DEG2RAD;
    Vec3 target{0.0, 0.0, 25.0};
    Vec3 eye{
        target.x + m_camDist * std::cos(pitch) * std::sin(yaw),
        target.y + m_camDist * std::sin(pitch),
        target.z + m_camDist * std::cos(pitch) * std::cos(yaw)
    };

    Mat4 V = Mat4::lookAt(eye, target, {0.0, 1.0, 0.0});
    Mat4 P = Mat4::perspective(m_fovDeg, static_cast<double>(W) / H, 5.0, 2500.0);
    Mat4 PV = P * V;

    auto projectWorldPoint = [&](const Vec3 &wp, Vec3 &outScreen) -> bool {
        Vec4 clip = PV * Vec4{wp.x, wp.y, wp.z, 1.0};
        if (clip.w <= 1e-4) return false;
        // Обязательное перспективное деление на w -> NDC [-1, 1]
        double ndcX = clip.x / clip.w;
        double ndcY = clip.y / clip.w;
        double ndcZ = clip.z / clip.w;
        outScreen.x = (ndcX * 0.5 + 0.5) * W;
        outScreen.y = (0.5 - ndcY * 0.5) * H;
        outScreen.z = ndcZ;
        return true;
    };

    QImage fb(W, H, QImage::Format_RGB32);
    fb.fill(qRgb(248, 250, 252));
    std::vector<float> zbuf(static_cast<size_t>(W) * H, 2.0f);

    std::vector<Vec3> worldVerts;
    std::vector<Vec3> screenVerts;
    std::vector<bool> validVerts;
    bool mirrored = (m_model.det3x3() < 0.0);

    if (m_mesh)
    {
        size_t nV = m_mesh->vertices.size();
        worldVerts.resize(nV);
        screenVerts.resize(nV);
        validVerts.resize(nV, false);

        for (size_t i = 0; i < nV; ++i)
        {
            Vec4 wv = m_model * m_mesh->vertices[i];
            double invW = (std::abs(wv.w) > 1e-12) ? (1.0 / wv.w) : 1.0;
            worldVerts[i] = {wv.x * invW, wv.y * invW, wv.z * invW};
            validVerts[i] = projectWorldPoint(worldVerts[i], screenVerts[i]);
        }

        if (m_solidMode)
        {
            for (const auto &t : m_mesh->triangles)
            {
                if (!validVerts[t.i0] || !validVerts[t.i1] || !validVerts[t.i2]) continue;

                const Vec3 &v0 = worldVerts[t.i0];
                const Vec3 &v1 = worldVerts[t.i1];
                const Vec3 &v2 = worldVerts[t.i2];

                Vec3 normal = Vec3::cross(v1 - v0, v2 - v0).normalized();
                // Учёт зеркального отражения при отрицательном масштабе (Sx < 0)
                if (mirrored) normal = -normal;

                Vec3 center = (v0 + v1 + v2) * (1.0 / 3.0);
                Vec3 viewDir = (eye - center).normalized();

                if (m_backfaceCulling && Vec3::dot(normal, viewDir) <= 0.0)
                {
                    continue;
                }

                // Плоское освещение по модели диффузного отражения Ламберта
                Vec3 lightDir = (m_lightPos - center).normalized();
                double ndotl = std::max(0.0, Vec3::dot(normal, lightDir));
                double intensity = std::clamp(0.18 + 0.82 * ndotl, 0.0, 1.0);

                int r = static_cast<int>(55  + 145 * intensity);
                int g = static_cast<int>(105 + 125 * intensity);
                int b = static_cast<int>(165 + 80  * intensity);
                rasterizeTriangleZBuf(fb, zbuf, screenVerts[t.i0], screenVerts[t.i1], screenVerts[t.i2], qRgb(r, g, b));
            }
        }
    }

    painter.drawImage(0, 0, fb);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // Отрисовка координатных осей X, Y, Z
    auto drawAxis3D = [&](const Vec3 &a, const Vec3 &b, const QColor &col, const QString &lbl) {
        Vec3 sa, sb;
        if (projectWorldPoint(a, sa) && projectWorldPoint(b, sb))
        {
            painter.setPen(QPen(col, 1.8));
            painter.drawLine(QPointF(sa.x, sa.y), QPointF(sb.x, sb.y));
            painter.drawText(QPointF(sb.x + 4, sb.y), lbl);
        }
    };
    drawAxis3D({0, 0, 0}, {150, 0, 0}, QColor(210, 40, 40), "X");
    drawAxis3D({0, 0, 0}, {0, 150, 0}, QColor(30, 150, 50), "Y");
    drawAxis3D({0, 0, 0}, {0, 0, 150}, QColor(30, 80, 210), "Z");

    // Отрисовка произвольной оси вращения P1P2 пунктиром
    Vec3 axisDir = m_axisP2 - m_axisP1;
    if (axisDir.length() > 1e-6)
    {
        Vec3 ext1 = m_axisP1 - axisDir.normalized() * 80.0;
        Vec3 ext2 = m_axisP2 + axisDir.normalized() * 80.0;
        Vec3 sA, sB, sP1, sP2;
        if (projectWorldPoint(ext1, sA) && projectWorldPoint(ext2, sB))
        {
            painter.setPen(QPen(QColor(210, 100, 0), 2.0, Qt::DashLine));
            painter.drawLine(QPointF(sA.x, sA.y), QPointF(sB.x, sB.y));
        }
        if (projectWorldPoint(m_axisP1, sP1))
        {
            painter.setBrush(QColor(210, 100, 0));
            painter.drawEllipse(QPointF(sP1.x, sP1.y), 4, 4);
            painter.drawText(QPointF(sP1.x + 6, sP1.y - 4), "P1");
        }
        if (projectWorldPoint(m_axisP2, sP2))
        {
            painter.setBrush(QColor(210, 100, 0));
            painter.drawEllipse(QPointF(sP2.x, sP2.y), 4, 4);
            painter.drawText(QPointF(sP2.x + 6, sP2.y - 4), "P2");
        }
        painter.setBrush(Qt::NoBrush);
    }

    // Каркас (если выбран каркасный режим или включено наложение ребер)
    if (m_mesh && (!m_solidMode || m_wireOverlay))
    {
        painter.setPen(QPen(m_solidMode ? QColor(20, 35, 60, 90) : QColor(20, 60, 140), 1.1));
        for (const auto &e : m_mesh->uniqueEdges)
        {
            if (validVerts[e.first] && validVerts[e.second])
            {
                painter.drawLine(QPointF(screenVerts[e.first].x, screenVerts[e.first].y),
                                 QPointF(screenVerts[e.second].x, screenVerts[e.second].y));
            }
        }
    }
}

void ViewportWidget::renderOrtho(QPainter &painter)
{
    int W = width();
    int H = height();
    painter.fillRect(rect(), Qt::white);
    if (W < 4 || H < 4) return;

    // Проецирование точки 3D в 2D выбранной координатной плоскости
    auto project2D = [&](const Vec3 &p) -> QPointF {
        if (m_type == OrthoXY) return QPointF(p.x, p.y);
        if (m_type == OrthoXZ) return QPointF(p.x, p.z);
        return QPointF(p.y, p.z); // OrthoYZ
    };

    // Автоматическое центрирование и масштабирование под размер окна просмотра
    double minU = -140.0, maxU = 140.0, minV = -140.0, maxV = 140.0;
    std::vector<Vec3> worldVerts;
    if (m_mesh)
    {
        worldVerts.reserve(m_mesh->vertices.size());
        for (const auto &v : m_mesh->vertices)
        {
            Vec4 wv = m_model * v;
            double invW = (std::abs(wv.w) > 1e-12) ? (1.0 / wv.w) : 1.0;
            Vec3 p{wv.x * invW, wv.y * invW, wv.z * invW};
            worldVerts.push_back(p);
            QPointF q = project2D(p);
            minU = std::min(minU, q.x() - 25.0);
            maxU = std::max(maxU, q.x() + 25.0);
            minV = std::min(minV, q.y() - 25.0);
            maxV = std::max(maxV, q.y() + 25.0);
        }
    }

    double spanU = std::max(1.0, maxU - minU);
    double spanV = std::max(1.0, maxV - minV);
    double scale = 0.85 * std::min(W / spanU, H / spanV);
    double midU = 0.5 * (minU + maxU);
    double midV = 0.5 * (minV + maxV);

    auto toScreen = [&](double u, double v) -> QPointF {
        return QPointF(W * 0.5 + (u - midU) * scale,
                       H * 0.5 - (v - midV) * scale);
    };

    // Сетка с адаптивным шагом
    double step = 50.0;
    while (step * scale < 30.0) step *= 2.0;
    while (step * scale > 100.0) step *= 0.5;

    painter.setPen(QPen(QColor(235, 235, 235), 1));
    double uStart = std::floor((midU - W / (2 * scale)) / step) * step;
    double uEnd = midU + W / (2 * scale);
    for (double u = uStart; u <= uEnd; u += step)
    {
        QPointF s = toScreen(u, 0);
        painter.drawLine(QPointF(s.x(), 0), QPointF(s.x(), H));
    }
    double vStart = std::floor((midV - H / (2 * scale)) / step) * step;
    double vEnd = midV + H / (2 * scale);
    for (double v = vStart; v <= vEnd; v += step)
    {
        QPointF s = toScreen(0, v);
        painter.drawLine(QPointF(0, s.y()), QPointF(W, s.y()));
    }

    // Оси координат и подписи
    QPointF origin = toScreen(0, 0);
    QString lblH = (m_type == OrthoYZ) ? "Y" : "X";
    QString lblV = (m_type == OrthoXY) ? "Y" : "Z";

    painter.setPen(QPen(QColor(100, 100, 100), 1.4));
    painter.drawLine(QPointF(0, origin.y()), QPointF(W, origin.y()));
    painter.drawLine(QPointF(origin.x(), 0), QPointF(origin.x(), H));

    QFont f = painter.font();
    f.setPointSize(8);
    painter.setFont(f);
    painter.setPen(QColor(70, 70, 70));
    painter.drawText(W - 18, std::clamp(origin.y() - 4.0, 16.0, H - 6.0), lblH);
    painter.drawText(std::clamp(origin.x() + 5.0, 6.0, W - 20.0), 36, lblV);

    for (double u = uStart; u <= uEnd; u += step)
    {
        if (std::abs(u) < 1e-3) continue;
        QPointF s = toScreen(u, 0);
        painter.drawText(QPointF(s.x() + 2, std::clamp(origin.y() + 12.0, 14.0, H - 4.0)),
                         QString::number(static_cast<int>(std::round(u))));
    }

    // Отрисовка пунктирной оси вращения P1P2 на ортографическом виде
    if ((m_axisP2 - m_axisP1).length() > 1e-6)
    {
        QPointF q1 = project2D(m_axisP1);
        QPointF q2 = project2D(m_axisP2);
        painter.setPen(QPen(QColor(210, 100, 0), 1.6, Qt::DashLine));
        painter.drawLine(toScreen(q1.x(), q1.y()), toScreen(q2.x(), q2.y()));
    }

    // Отрисовка ребер модели
    if (m_mesh)
    {
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setPen(QPen(QColor(25, 75, 165), 1.15));
        for (const auto &e : m_mesh->uniqueEdges)
        {
            QPointF a = project2D(worldVerts[e.first]);
            QPointF b = project2D(worldVerts[e.second]);
            painter.drawLine(toScreen(a.x(), a.y()), toScreen(b.x(), b.y()));
        }
    }
}

void ViewportWidget::wheelEvent(QWheelEvent *event)
{
    if (m_type != Perspective) return;
    double factor = (event->angleDelta().y() > 0) ? 0.9 : 1.11;
    m_camDist = std::clamp(m_camDist * factor, 80.0, 1400.0);
    update();
}

void ViewportWidget::mousePressEvent(QMouseEvent *event)
{
    if (m_type == Perspective && event->button() == Qt::LeftButton)
    {
        m_dragging = true;
        m_lastMouse = event->pos();
    }
}

void ViewportWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_dragging) return;
    QPoint diff = event->pos() - m_lastMouse;
    m_lastMouse = event->pos();
    m_camYawDeg -= diff.x() * 0.5;
    m_camPitchDeg = std::clamp(m_camPitchDeg + diff.y() * 0.5, -85.0, 85.0);
    update();
}

void ViewportWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) m_dragging = false;
}