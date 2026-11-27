#include "benchmarkchartwidget.h"
#include <QPainter>
#include <algorithm>

BenchmarkChartWidget::BenchmarkChartWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(320, 260);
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
        p.drawText(rect(), Qt::AlignCenter, "Нет данных (запустите бенчмарк)");
        return;
    }

    const int left = 60, right = 20, top = 35, bottom = 50;
    QRect plotRect(left, top, width() - left - right, height() - top - bottom);
    if (plotRect.width() <= 10 || plotRect.height() <= 10) return;

    // Заголовок
    QFont f = p.font();
    f.setBold(true);
    p.setFont(f);
    p.setPen(Qt::black);
    p.drawText(QRect(0, 5, width(), 24), Qt::AlignCenter, m_title);

    // Поиск максимумов по осям
    double maxX = 1.0, maxY = 1.0;
    for (const auto &s : m_series)
    {
        for (const auto &pt : s.points)
        {
            maxX = std::max(maxX, pt.x());
            maxY = std::max(maxY, pt.y());
        }
    }
    maxY *= 1.1;

    // Сетка и подписи осей
    f.setBold(false);
    f.setPointSize(8);
    p.setFont(f);

    const int ticks = 5;
    for (int i = 0; i <= ticks; ++i)
    {
        double frac = static_cast<double>(i) / ticks;
        int y = plotRect.bottom() - static_cast<int>(frac * plotRect.height());
        p.setPen(QColor(230, 230, 230));
        p.drawLine(plotRect.left(), y, plotRect.right(), y);
        p.setPen(Qt::black);
        p.drawText(QRect(0, y - 8, left - 6, 16), Qt::AlignRight | Qt::AlignVCenter,
                   QString::number(frac * maxY, 'f', 1));

        int x = plotRect.left() + static_cast<int>(frac * plotRect.width());
        p.setPen(QColor(230, 230, 230));
        p.drawLine(x, plotRect.top(), x, plotRect.bottom());
        p.setPen(Qt::black);
        p.drawText(QRect(x - 25, plotRect.bottom() + 4, 50, 16), Qt::AlignCenter,
                   QString::number(static_cast<int>(frac * maxX)));
    }

    // Оси
    p.setPen(QPen(Qt::black, 1.5));
    p.drawLine(plotRect.bottomLeft(), plotRect.bottomRight());
    p.drawLine(plotRect.bottomLeft(), plotRect.topLeft());

    p.drawText(QRect(plotRect.left(), height() - 22, plotRect.width(), 18), Qt::AlignCenter, m_xLabel);
    p.drawText(6, top - 16, m_yLabel);

    // Кривые
    for (const auto &s : m_series)
    {
        p.setPen(QPen(s.color, 2));
        for (int i = 1; i < s.points.size(); ++i)
        {
            QPointF p1(plotRect.left() + (s.points[i - 1].x() / maxX) * plotRect.width(),
                       plotRect.bottom() - (s.points[i - 1].y() / maxY) * plotRect.height());
            QPointF p2(plotRect.left() + (s.points[i].x() / maxX) * plotRect.width(),
                       plotRect.bottom() - (s.points[i].y() / maxY) * plotRect.height());
            p.drawLine(p1, p2);
            p.setBrush(s.color);
            p.drawEllipse(p2, 3, 3);
        }
    }

    // Легенда в левом верхнем углу графика
    int lx = plotRect.left() + 10;
    int ly = plotRect.top() + 8;
    for (const auto &s : m_series)
    {
        p.fillRect(lx, ly, 12, 10, s.color);
        p.setPen(Qt::black);
        p.drawText(lx + 18, ly + 9, s.name);
        ly += 15;
    }
}