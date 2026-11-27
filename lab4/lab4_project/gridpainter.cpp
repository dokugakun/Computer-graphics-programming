#include "gridpainter.h"
#include <QPainter>
#include <QWheelEvent>
#include <QMouseEvent>
#include <cmath>
#include <algorithm>

GridPainter::GridPainter(QWidget *parent)
    : QWidget(parent)
{
    setMouseTracking(true);
    setMinimumSize(400, 400);
}

void GridPainter::setGrid(const VirtualGrid *grid)
{
    m_grid = grid;
    update();
}

void GridPainter::setCellSize(int size)
{
    m_cellSize = std::clamp(size, 4, 60);
    update();
}

void GridPainter::resetView()
{
    m_panOffset = QPoint(0, 0);
    update();
}

void GridPainter::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), Qt::white);

    int centerX = width() / 2 + m_panOffset.x();
    int centerY = height() / 2 + m_panOffset.y();

    // Видимый диапазон логических координат
    int visMinX = static_cast<int>(std::floor(static_cast<double>(-centerX) / m_cellSize)) - 1;
    int visMaxX = static_cast<int>(std::ceil(static_cast<double>(width() - centerX) / m_cellSize)) + 1;
    int visMinY = static_cast<int>(std::floor(static_cast<double>(centerY - height()) / m_cellSize)) - 1;
    int visMaxY = static_cast<int>(std::ceil(static_cast<double>(centerY) / m_cellSize)) + 1;

    // 1. Отрисовка пикселей исключительно из VirtualGrid
    // Пиксель (x, y) привязан к дискретной ячейке [x, x+1] x [y, y+1]
    if (m_grid)
    {
        int xStart = std::max(visMinX, m_grid->minX());
        int xEnd = std::min(visMaxX, m_grid->maxX());
        int yStart = std::max(visMinY, m_grid->minY());
        int yEnd = std::min(visMaxY, m_grid->maxY());

        for (int y = yStart; y <= yEnd; ++y)
        {
            for (int x = xStart; x <= xEnd; ++x)
            {
                double intensity = m_grid->getPixel(x, y);
                if (intensity > 0.0)
                {
                    int sx = centerX + x * m_cellSize;
                    int sy = centerY - (y + 1) * m_cellSize;
                    int alpha = static_cast<int>(std::round(intensity * 255.0));
                    painter.fillRect(sx, sy, m_cellSize, m_cellSize, QColor(20, 60, 180, alpha));
                }
            }
        }
    }

    // 2. Линии дискретной сетки
    if (m_cellSize >= 6)
    {
        painter.setPen(QPen(QColor(220, 220, 220), 1));
        for (int x = visMinX; x <= visMaxX; ++x)
        {
            int sx = centerX + x * m_cellSize;
            painter.drawLine(sx, 0, sx, height());
        }
        for (int y = visMinY; y <= visMaxY; ++y)
        {
            int sy = centerY - y * m_cellSize;
            painter.drawLine(0, sy, width(), sy);
        }
    }

    // 3. Оси координат
    painter.setPen(QPen(Qt::black, 2));
    painter.drawLine(0, centerY, width(), centerY); // Ось X
    painter.drawLine(centerX, 0, centerX, height()); // Ось Y

    // Стрелки и названия осей
    QFont axisFont = painter.font();
    axisFont.setPointSize(9);
    axisFont.setBold(true);
    painter.setFont(axisFont);
    painter.drawText(width() - 20, centerY - 6, "X");
    painter.drawText(centerX + 8, 16, "Y");

    // 4. Подписи координат (динамический шаг, чтобы не налезали друг на друга)
    QFont tickFont = painter.font();
    tickFont.setBold(false);
    tickFont.setPointSize(8);
    painter.setFont(tickFont);
    painter.setPen(QColor(60, 60, 60));

    int step = 1;
    if (m_cellSize < 10) step = 10;
    else if (m_cellSize < 18) step = 5;
    else if (m_cellSize < 26) step = 2;

    for (int x = visMinX; x <= visMaxX; ++x)
    {
        if (x != 0 && x % step == 0)
        {
            int sx = centerX + x * m_cellSize;
            painter.drawLine(sx, centerY - 3, sx, centerY + 3);
            painter.drawText(sx + 2, centerY + 14, QString::number(x));
        }
    }
    for (int y = visMinY; y <= visMaxY; ++y)
    {
        if (y != 0 && y % step == 0)
        {
            int sy = centerY - y * m_cellSize;
            painter.drawLine(centerX - 3, sy, centerX + 3, sy);
            painter.drawText(centerX + 5, sy - 2, QString::number(y));
        }
    }
    painter.drawText(centerX + 4, centerY + 14, "0");
}

void GridPainter::wheelEvent(QWheelEvent *event)
{
    int delta = event->angleDelta().y() > 0 ? 2 : -2;
    setCellSize(m_cellSize + delta);
    emit zoomChanged(m_cellSize);
}

void GridPainter::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
    {
        m_dragging = true;
        m_lastMousePos = event->pos();
    }
}

void GridPainter::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragging)
    {
        QPoint diff = event->pos() - m_lastMousePos;
        m_panOffset += diff;
        m_lastMousePos = event->pos();
        update();
    }

    int centerX = width() / 2 + m_panOffset.x();
    int centerY = height() / 2 + m_panOffset.y();
    int gx = static_cast<int>(std::floor(static_cast<double>(event->pos().x() - centerX) / m_cellSize));
    int gy = static_cast<int>(std::floor(static_cast<double>(centerY - event->pos().y()) / m_cellSize));
    double val = m_grid ? m_grid->getPixel(gx, gy) : 0.0;
    emit hoveredCellChanged(gx, gy, val);
}

void GridPainter::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
    {
        m_dragging = false;
    }
}