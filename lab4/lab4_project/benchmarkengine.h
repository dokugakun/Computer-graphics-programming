#ifndef BENCHMARKENGINE_H
#define BENCHMARKENGINE_H

#include <QString>
#include <QVector>
#include <QPointF>
#include <QColor>

struct ChartSeries
{
    QString name;
    QColor color;
    QVector<QPointF> points;
};

struct BenchmarkReport
{
    QString summaryText;
    QVector<ChartSeries> countSeries;
    QVector<ChartSeries> lengthSeries;
};

class BenchmarkEngine
{
public:
    static BenchmarkReport runFullBenchmark();
};

#endif // BENCHMARKENGINE_H