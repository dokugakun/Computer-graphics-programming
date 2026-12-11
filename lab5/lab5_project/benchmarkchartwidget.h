#ifndef BENCHMARKCHARTWIDGET_H
#define BENCHMARKCHARTWIDGET_H

#include <QWidget>
#include <QVector>
#include <QPointF>
#include <QColor>
#include <QString>

struct ChartSeries
{
    QString name;
    QColor color;
    QVector<QPointF> points;
};

class BenchmarkChartWidget : public QWidget
{
    Q_OBJECT
public:
    explicit BenchmarkChartWidget(QWidget *parent = nullptr);

    void setChartData(const QString &title,
                      const QString &xLabel,
                      const QString &yLabel,
                      const QVector<ChartSeries> &series);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_title;
    QString m_xLabel;
    QString m_yLabel;
    QVector<ChartSeries> m_series;
};

#endif // BENCHMARKCHARTWIDGET_H