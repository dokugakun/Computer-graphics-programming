#ifndef CLIPCANVAS_H
#define CLIPCANVAS_H

#include <QWidget>
#include <QPixmap>
#include <QElapsedTimer>
#include <vector>
#include "geometry.h"
#include "quadtree.h"

class ClipCanvas : public QWidget
{
    Q_OBJECT
public:
    enum Mode { ModeSegments = 0, ModePolygons = 1, ModeBigData = 2 };
    enum LineAlgo { AlgoLiangBarsky = 0, AlgoSutherlandCohen = 1 };

    explicit ClipCanvas(QWidget *parent = nullptr);

    void setMode(Mode mode);
    void setLineAlgo(LineAlgo algo);
    void setUseAABB(bool enabled);
    void setShowQuadtreeGrid(bool show);

    void setSegmentsAndWindow(const std::vector<Geom::Segment2D> &segs, const Geom::Rect2D &win);
    void setPolygonScene(const Geom::Polygon2D &subject, const Geom::Polygon2D &clipper, bool useRectWindow);
    void setBigDataScene(const std::vector<Geom::Segment2D> *segs,
                         const Quadtree *tree,
                         const Geom::Rect2D &win);
    void invalidateBigDataCache();
    void resetView(double scale = 4.0);

    Geom::Rect2D clipWindow() const { return m_clipWin; }

signals:
    void statsUpdated(const QString &text);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    QPointF worldToScreen(const Geom::Point2D &p) const;
    Geom::Point2D screenToWorld(const QPointF &s) const;
    void drawAxesAndGrid(QPainter &p);
    void rebuildBigDataBgCache();

    Mode m_mode = ModeSegments;
    LineAlgo m_lineAlgo = AlgoLiangBarsky;
    bool m_useAABB = true;
    bool m_showQuadtree = true;

    double m_scale = 4.0;
    QPointF m_panOffset{0.0, 0.0};

    Geom::Rect2D m_clipWin{-40.0, -30.0, 40.0, 30.0};
    std::vector<Geom::Segment2D> m_segments;

    Geom::Polygon2D m_subjectPoly;
    Geom::Polygon2D m_customClipPoly;
    bool m_polyUsesRectWindow = true;

    const std::vector<Geom::Segment2D> *m_bigSegments = nullptr;
    const Quadtree *m_quadtree = nullptr;
    std::vector<int> m_queryBuffer;
    QPixmap m_bigDataBgCache;
    bool m_bgCacheDirty = true;

    enum DragMode { DragNone, DragPan, DragMoveWin, DragResizeTR, DragResizeBL };
    DragMode m_dragMode = DragNone;
    QPointF m_lastMouseScreen;
    Geom::Point2D m_lastMouseWorld;

    QElapsedTimer m_fpsTimer;
    int m_frameCounter = 0;
    double m_currentFps = 60.0;
};

#endif // CLIPCANVAS_H