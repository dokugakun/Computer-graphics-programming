#include "benchmarkchartwidget.h"
#include <QPainter>
#include <algorithm>

BenchmarkChartWidget::BenchmarkChartWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(340, 260);
}

void BenchmarkChartWidget::setChartData(const QString &title,
                                        const QString &xLabel,
                                        const QString &yLabel,
                                        const QVector<ChartSeries> &series)
{
    m_title = title;
    m_xLabel = xLabel;
    m_yLabel = yLabel;
    m_series = series;
    update();
}

void BenchmarkChartWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.fillRect(rect(), Qt::white);

    if (m_series.isEmpty())
    {
        p.setPen(Qt::gray);
        p.drawText(rect(), Qt::AlignCenter, "Запустите бенчмарк для построения графиков");
        return;
    }

    const int left = 65, right = 20, top = 36, bottom = 50;
    QRect plot(left, top, width() - left - right, height() - top - bottom);
    if (plot.width() <= 10 || plot.height() <= 10) return;

    QFont f = p.font();
    f.setBold(true);
    p.setFont(f);
    p.setPen(Qt::black);
    p.drawText(QRect(0, 6, width(), 22), Qt::AlignCenter, m_title);

    double minX = 1e18, maxX = -1e18, maxY = 0.001;
    for (const auto &s : m_series)
    {
        for (const auto &pt : s.points)
        {
            minX = std::min(minX, pt.x());
            maxX = std::max(maxX, pt.x());
            maxY = std::max(maxY, pt.y());
        }
    }
    if (maxX <= minX) maxX = minX + 1.0;
    maxY *= 1.15;

    f.setBold(false);
    f.setPointSize(8);
    p.setFont(f);

    const int ticks = 5;
    for (int i = 0; i <= ticks; ++i)
    {
        double frac = static_cast<double>(i) / ticks;
        int y = plot.bottom() - static_cast<int>(frac * plot.height());
        p.setPen(QColor(230, 230, 230));
        p.drawLine(plot.left(), y, plot.right(), y);
        p.setPen(Qt::black);
        p.drawText(QRect(2, y - 8, left - 8, 16), Qt::AlignRight | Qt::AlignVCenter,
                   QString::number(frac * maxY, 'f', 2));

        int x = plot.left() + static_cast<int>(frac * plot.width());
        p.setPen(QColor(230, 230, 230));
        p.drawLine(x, plot.top(), x, plot.bottom());
        p.setPen(Qt::black);
        double xVal = minX + frac * (maxX - minX);
        p.drawText(QRect(x - 28, plot.bottom() + 4, 56, 16), Qt::AlignCenter,
                   QString::number(xVal, 'g', 5));
    }

    p.setPen(QPen(Qt::black, 1.5));
    p.drawLine(plot.bottomLeft(), plot.bottomRight());
    p.drawLine(plot.bottomLeft(), plot.topLeft());

    p.drawText(QRect(plot.left(), height() - 22, plot.width(), 18), Qt::AlignCenter, m_xLabel);
    p.drawText(6, top - 16, m_yLabel);

    for (const auto &s : m_series)
    {
        p.setPen(QPen(s.color, 2.2));
        for (int i = 0; i < s.points.size(); ++i)
        {
            auto mapPt = [&](const QPointF &pt) {
                return QPointF(
                    plot.left() + ((pt.x() - minX) / (maxX - minX)) * plot.width(),
                    plot.bottom() - (pt.y() / maxY) * plot.height());
            };
            QPointF pCur = mapPt(s.points[i]);
            if (i > 0) p.drawLine(mapPt(s.points[i - 1]), pCur);
            p.setBrush(s.color);
            p.drawEllipse(pCur, 3.2, 3.2);
        }
    }

    int lx = plot.left() + 10;
    int ly = plot.top() + 8;
    for (const auto &s : m_series)
    {
        p.fillRect(lx, ly, 12, 10, s.color);
        p.setPen(Qt::black);
        p.drawText(lx + 18, ly + 9, s.name);
        ly += 15;
    }
}