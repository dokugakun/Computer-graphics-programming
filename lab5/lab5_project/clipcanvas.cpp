#include "clipcanvas.h"
#include "lineclipper.h"
#include "polygonclipper.h"
#include <QPainter>
#include <QPainterPath>
#include <QWheelEvent>
#include <QMouseEvent>
#include <chrono>
#include <cmath>

ClipCanvas::ClipCanvas(QWidget *parent)
    : QWidget(parent)
{
    setMouseTracking(true);
    setMinimumSize(500, 450);
    m_fpsTimer.start();
}

void ClipCanvas::setMode(Mode mode)
{
    m_mode = mode;
    m_bgCacheDirty = true;
    update();
}

void ClipCanvas::setLineAlgo(LineAlgo algo)
{
    m_lineAlgo = algo;
    update();
}

void ClipCanvas::setUseAABB(bool enabled)
{
    m_useAABB = enabled;
    update();
}

void ClipCanvas::setShowQuadtreeGrid(bool show)
{
    m_showQuadtree = show;
    m_bgCacheDirty = true;
    update();
}

void ClipCanvas::setSegmentsAndWindow(const std::vector<Geom::Segment2D> &segs, const Geom::Rect2D &win)
{
    m_segments = segs;
    m_clipWin = win;
    update();
}

void ClipCanvas::setPolygonScene(const Geom::Polygon2D &subject, const Geom::Polygon2D &clipper, bool useRectWindow)
{
    m_subjectPoly = subject;
    m_customClipPoly = clipper;
    m_polyUsesRectWindow = useRectWindow;
    update();
}

void ClipCanvas::setBigDataScene(const std::vector<Geom::Segment2D> *segs,
                                 const Quadtree *tree,
                                 const Geom::Rect2D &win)
{
    m_bigSegments = segs;
    m_quadtree = tree;
    m_clipWin = win;
    m_bgCacheDirty = true;
    update();
}

void ClipCanvas::invalidateBigDataCache()
{
    m_bgCacheDirty = true;
    update();
}

void ClipCanvas::resetView(double scale)
{
    m_scale = scale;
    m_panOffset = QPointF(0.0, 0.0);
    m_bgCacheDirty = true;
    update();
}

QPointF ClipCanvas::worldToScreen(const Geom::Point2D &p) const
{
    double cx = width() * 0.5 + m_panOffset.x();
    double cy = height() * 0.5 + m_panOffset.y();
    return QPointF(cx + p.x * m_scale, cy - p.y * m_scale);
}

Geom::Point2D ClipCanvas::screenToWorld(const QPointF &s) const
{
    double cx = width() * 0.5 + m_panOffset.x();
    double cy = height() * 0.5 + m_panOffset.y();
    return Geom::Point2D{(s.x() - cx) / m_scale, (cy - s.y()) / m_scale};
}

void ClipCanvas::drawAxesAndGrid(QPainter &p)
{
    Geom::Point2D tl = screenToWorld(QPointF(0, 0));
    Geom::Point2D br = screenToWorld(QPointF(width(), height()));

    double step = 10.0;
    double pxPerStep = step * m_scale;
    while (pxPerStep < 35.0) { step *= 2.0; pxPerStep = step * m_scale; }
    while (pxPerStep > 120.0) { step *= 0.5; pxPerStep = step * m_scale; }

    p.setPen(QPen(QColor(235, 235, 235), 1));
    double startX = std::floor(tl.x / step) * step;
    for (double x = startX; x <= br.x; x += step)
    {
        QPointF s = worldToScreen({x, 0});
        p.drawLine(QPointF(s.x(), 0), QPointF(s.x(), height()));
    }
    double startY = std::floor(br.y / step) * step;
    for (double y = startY; y <= tl.y; y += step)
    {
        QPointF s = worldToScreen({0, y});
        p.drawLine(QPointF(0, s.y()), QPointF(width(), s.y()));
    }

    QPointF origin = worldToScreen({0, 0});
    p.setPen(QPen(QColor(110, 110, 110), 1.5));
    p.drawLine(QPointF(0, origin.y()), QPointF(width(), origin.y()));
    p.drawLine(QPointF(origin.x(), 0), QPointF(origin.x(), height()));

    QFont f = p.font();
    f.setPointSize(8);
    p.setFont(f);
    p.setPen(QColor(80, 80, 80));

    for (double x = startX; x <= br.x; x += step)
    {
        if (std::abs(x) < step * 0.1) continue;
        QPointF s = worldToScreen({x, 0});
        p.drawText(QPointF(s.x() + 2, std::clamp(origin.y() + 12.0, 12.0, height() - 4.0)),
                   QString::number(x, 'g', 4));
    }
    for (double y = startY; y <= tl.y; y += step)
    {
        if (std::abs(y) < step * 0.1) continue;
        QPointF s = worldToScreen({0, y});
        p.drawText(QPointF(std::clamp(origin.x() + 4.0, 4.0, width() - 40.0), s.y() - 2),
                   QString::number(y, 'g', 4));
    }
}

void ClipCanvas::rebuildBigDataBgCache()
{
    m_bigDataBgCache = QPixmap(size());
    m_bigDataBgCache.fill(Qt::white);
    QPainter p(&m_bigDataBgCache);

    drawAxesAndGrid(p);

    if (m_bigSegments && !m_bigSegments->empty())
    {
        // Рисуем репрезентативный срез фона (до 25 000 отрезков) для сохранения 60 FPS
        p.setPen(QPen(QColor(210, 215, 225), 1));
        size_t total = m_bigSegments->size();
        size_t stride = std::max<size_t>(1, total / 25000);
        for (size_t i = 0; i < total; i += stride)
        {
            const auto &s = (*m_bigSegments)[i];
            p.drawLine(worldToScreen(s.p1), worldToScreen(s.p2));
        }
    }

    if (m_showQuadtree && m_quadtree && !m_quadtree->empty())
    {
        p.setPen(QPen(QColor(180, 200, 240, 140), 1));
        for (const auto &node : m_quadtree->nodes())
        {
            if (node.isLeaf())
            {
                QPointF bl = worldToScreen({node.bounds.xmin, node.bounds.ymin});
                QPointF tr = worldToScreen({node.bounds.xmax, node.bounds.ymax});
                p.drawRect(QRectF(bl.x(), tr.y(), tr.x() - bl.x(), bl.y() - tr.y()));
            }
        }
    }
    m_bgCacheDirty = false;
}

void ClipCanvas::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, m_mode != ModeBigData);

    auto drawWindowRect = [&]() {
        QPointF bl = worldToScreen({m_clipWin.xmin, m_clipWin.ymin});
        QPointF tr = worldToScreen({m_clipWin.xmax, m_clipWin.ymax});
        QRectF r(bl.x(), tr.y(), tr.x() - bl.x(), bl.y() - tr.y());
        p.setPen(QPen(QColor(20, 90, 220), 2.2));
        p.setBrush(QColor(20, 90, 220, 18));
        p.drawRect(r);

        // Маркеры изменения размера в углах
        p.setBrush(QColor(20, 90, 220));
        p.drawRect(QRectF(tr.x() - 4, tr.y() - 4, 8, 8));
        p.drawRect(QRectF(bl.x() - 4, bl.y() - 4, 8, 8));
    };

    if (m_mode == ModeSegments)
    {
        p.fillRect(rect(), Qt::white);
        drawAxesAndGrid(p);

        // 1. Исходные отрезки (красно-серый пунктир)
        p.setPen(QPen(QColor(210, 90, 90), 1.4, Qt::DashLine));
        for (const auto &s : m_segments)
        {
            QPointF a = worldToScreen(s.p1);
            QPointF b = worldToScreen(s.p2);
            if (std::hypot(a.x() - b.x(), a.y() - b.y()) < 1.5)
                p.drawEllipse(a, 4, 4);
            else
                p.drawLine(a, b);
        }

        // 2. Отсечение и статистика обоих алгоритмов
        Geom::OpStats statsLB, statsSC;
        std::vector<Geom::Segment2D> visible;
        visible.reserve(m_segments.size());

        auto t0 = std::chrono::steady_clock::now();
        for (const auto &s : m_segments)
        {
            Geom::Segment2D out;
            bool ok = LineClipper::clipLiangBarsky(s, m_clipWin, out, statsLB, m_useAABB);
            if (ok && m_lineAlgo == AlgoLiangBarsky) visible.push_back(out);
        }
        auto t1 = std::chrono::steady_clock::now();
        statsLB.elapsedMs = std::chrono::duration<double, std::milli>(t1 - t0).count();

        auto t2 = std::chrono::steady_clock::now();
        for (const auto &s : m_segments)
        {
            Geom::Segment2D out;
            bool ok = LineClipper::clipSutherlandCohen(s, m_clipWin, out, statsSC, m_useAABB);
            if (ok && m_lineAlgo == AlgoSutherlandCohen) visible.push_back(out);
        }
        auto t3 = std::chrono::steady_clock::now();
        statsSC.elapsedMs = std::chrono::duration<double, std::milli>(t3 - t2).count();

        // 3. Окно и видимые части (зелёный)
        drawWindowRect();
        p.setPen(QPen(QColor(15, 165, 65), 3.0));
        p.setBrush(QColor(15, 165, 65));
        for (const auto &s : visible)
        {
            QPointF a = worldToScreen(s.p1);
            QPointF b = worldToScreen(s.p2);
            if (std::hypot(a.x() - b.x(), a.y() - b.y()) < 1.5)
                p.drawEllipse(a, 4.5, 4.5);
            else
                p.drawLine(a, b);
        }

        emit statsUpdated(QString(
                              "Отрезков: %1 | Видимых: %2 | Отсечено AABB: %3\n"
                              "Лианг-Барски (вар. 11): умн=%4, дел=%5\n"
                              "Сазерленд-Коэн: умн=%6, дел=%7")
                              .arg(statsLB.totalSegments)
                              .arg(visible.size())
                              .arg(statsLB.rejectedByAABB)
                              .arg(statsLB.multiplications).arg(statsLB.divisions)
                              .arg(statsSC.multiplications).arg(statsSC.divisions));
    }
    else if (m_mode == ModePolygons)
    {
        p.fillRect(rect(), Qt::white);
        drawAxesAndGrid(p);

        auto polyToPath = [&](const Geom::Polygon2D &poly) {
            QPainterPath path;
            path.setFillRule(Qt::OddEvenFill);
            for (const auto &ring : poly)
            {
                if (ring.size() < 3) continue;
                QPolygonF qpoly;
                for (const auto &pt : ring) qpoly << worldToScreen(pt);
                path.addPolygon(qpoly);
                path.closeSubpath();
            }
            return path;
        };

        // 1. Исходный многоугольник
        p.setPen(QPen(QColor(210, 80, 80), 2.0, Qt::DashLine));
        p.setBrush(QColor(210, 80, 80, 35));
        p.drawPath(polyToPath(m_subjectPoly));

        // 2. Отсекатель (либо подвижное прямоугольное окно, либо сложный многоугольник с дырой)
        Geom::Polygon2D activeClipper;
        if (m_polyUsesRectWindow)
        {
            activeClipper.push_back(Geom::rectToRingCCW(m_clipWin));
            drawWindowRect();
        }
        else
        {
            activeClipper = m_customClipPoly;
            p.setPen(QPen(QColor(20, 90, 220), 2.2));
            p.setBrush(QColor(20, 90, 220, 25));
            p.drawPath(polyToPath(activeClipper));
        }

        // 3. Отсечение по Уайлеру-Атертону
        auto t0 = std::chrono::steady_clock::now();
        Geom::Polygon2D clipped = PolygonClipper::clipWeilerAtherton(m_subjectPoly, activeClipper);
        auto t1 = std::chrono::steady_clock::now();
        double us = std::chrono::duration<double, std::micro>(t1 - t0).count();

        int outerCount = 0, holeCount = 0;
        for (const auto &r : clipped)
        {
            if (Geom::signedArea(r) > 0) outerCount++;
            else holeCount++;
        }

        p.setPen(QPen(QColor(15, 160, 65), 2.8));
        p.setBrush(QColor(15, 190, 75, 110));
        p.drawPath(polyToPath(clipped));

        emit statsUpdated(QString(
                              "Алгоритм Уайлера-Атертона (epsilon = 1e-7)\n"
                              "Результат: %1 внешних контуров, %2 внутренних дыр\n"
                              "Время отсечения: %3 мкс")
                              .arg(outerCount).arg(holeCount).arg(us, 0, 'f', 1));
    }
    else // ModeBigData (500 000 отрезков + Quadtree)
    {
        if (m_bgCacheDirty || m_bigDataBgCache.size() != size())
        {
            rebuildBigDataBgCache();
        }
        p.drawPixmap(0, 0, m_bigDataBgCache);

        Geom::OpStats stats;
        uint32_t visitedNodes = 0;
        double queryMs = 0.0;
        std::vector<Geom::Segment2D> visible;

        if (m_bigSegments && m_quadtree && !m_quadtree->empty())
        {
            auto t0 = std::chrono::steady_clock::now();
            m_quadtree->query(m_clipWin, m_queryBuffer, visitedNodes);

            visible.reserve(m_queryBuffer.size());
            for (int idx : m_queryBuffer)
            {
                Geom::Segment2D out;
                bool ok = (m_lineAlgo == AlgoLiangBarsky)
                              ? LineClipper::clipLiangBarsky((*m_bigSegments)[idx], m_clipWin, out, stats, m_useAABB)
                              : LineClipper::clipSutherlandCohen((*m_bigSegments)[idx], m_clipWin, out, stats, m_useAABB);
                if (ok) visible.push_back(out);
            }
            auto t1 = std::chrono::steady_clock::now();
            queryMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
        }

        drawWindowRect();

        // Отрисовка видимых отрезков внутри окна
        p.setPen(QPen(QColor(15, 165, 65), 1.4));
        for (const auto &s : visible)
        {
            p.drawLine(worldToScreen(s.p1), worldToScreen(s.p2));
        }

        m_frameCounter++;
        if (m_fpsTimer.elapsed() >= 400)
        {
            m_currentFps = m_frameCounter * 1000.0 / m_fpsTimer.elapsed();
            m_frameCounter = 0;
            m_fpsTimer.restart();
        }

        emit statsUpdated(QString(
                              "База: %1 отрезков | FPS: %2\n"
                              "Quadtree запрос + отсечение: %3 мс\n"
                              "Узлов дерева: %4 | Кандидатов: %5 | Видимых: %6")
                              .arg(m_bigSegments ? m_bigSegments->size() : 0)
                              .arg(m_currentFps, 0, 'f', 1)
                              .arg(queryMs, 0, 'f', 2)
                              .arg(visitedNodes)
                              .arg(m_queryBuffer.size())
                              .arg(visible.size()));
    }
}

void ClipCanvas::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    m_bgCacheDirty = true;
}

void ClipCanvas::wheelEvent(QWheelEvent *event)
{
    double factor = event->angleDelta().y() > 0 ? 1.15 : (1.0 / 1.15);
    m_scale = std::clamp(m_scale * factor, 0.1, 80.0);
    m_bgCacheDirty = true;
    update();
}

void ClipCanvas::mousePressEvent(QMouseEvent *event)
{
    m_lastMouseScreen = event->pos();
    m_lastMouseWorld = screenToWorld(m_lastMouseScreen);

    if (event->button() == Qt::RightButton || event->button() == Qt::MiddleButton)
    {
        m_dragMode = DragPan;
        return;
    }

    if (event->button() == Qt::LeftButton)
    {
        QPointF tr = worldToScreen({m_clipWin.xmax, m_clipWin.ymax});
        QPointF bl = worldToScreen({m_clipWin.xmin, m_clipWin.ymin});

        if (std::hypot(m_lastMouseScreen.x() - tr.x(), m_lastMouseScreen.y() - tr.y()) < 10.0)
            m_dragMode = DragResizeTR;
        else if (std::hypot(m_lastMouseScreen.x() - bl.x(), m_lastMouseScreen.y() - bl.y()) < 10.0)
            m_dragMode = DragResizeBL;
        else if (m_clipWin.containsPoint(m_lastMouseWorld))
            m_dragMode = DragMoveWin;
        else
            m_dragMode = DragPan;
    }
}

void ClipCanvas::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragMode == DragNone) return;

    QPointF curScreen = event->pos();
    Geom::Point2D curWorld = screenToWorld(curScreen);

    if (m_dragMode == DragPan)
    {
        m_panOffset += (curScreen - m_lastMouseScreen);
        m_bgCacheDirty = true;
    }
    else if (m_dragMode == DragMoveWin)
    {
        double dx = curWorld.x - m_lastMouseWorld.x;
        double dy = curWorld.y - m_lastMouseWorld.y;
        m_clipWin.xmin += dx; m_clipWin.xmax += dx;
        m_clipWin.ymin += dy; m_clipWin.ymax += dy;
    }
    else if (m_dragMode == DragResizeTR)
    {
        if (curWorld.x > m_clipWin.xmin + 1.0) m_clipWin.xmax = curWorld.x;
        if (curWorld.y > m_clipWin.ymin + 1.0) m_clipWin.ymax = curWorld.y;
    }
    else if (m_dragMode == DragResizeBL)
    {
        if (curWorld.x < m_clipWin.xmax - 1.0) m_clipWin.xmin = curWorld.x;
        if (curWorld.y < m_clipWin.ymax - 1.0) m_clipWin.ymin = curWorld.y;
    }

    m_lastMouseScreen = curScreen;
    m_lastMouseWorld = curWorld;
    update();
}

void ClipCanvas::mouseReleaseEvent(QMouseEvent *)
{
    m_dragMode = DragNone;
}