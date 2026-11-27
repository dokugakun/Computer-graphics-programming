#ifndef GRIDPAINTER_H
#define GRIDPAINTER_H

#include <QWidget>
#include <QPoint>
#include "virtualgrid.h"

class GridPainter : public QWidget
{
    Q_OBJECT
public:
    explicit GridPainter(QWidget *parent = nullptr);

    void setGrid(const VirtualGrid *grid);
    void setCellSize(int size);
    int cellSize() const { return m_cellSize; }
    void resetView();

signals:
    void hoveredCellChanged(int x, int y, double intensity);
    void zoomChanged(int newSize);

protected:
    void paintEvent(QPaintEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    const VirtualGrid *m_grid = nullptr;
    int m_cellSize = 20;
    QPoint m_panOffset{0, 0};
    bool m_dragging = false;
    QPoint m_lastMousePos;
};

#endif // GRIDPAINTER_H