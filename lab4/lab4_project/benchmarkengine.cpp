#include "benchmarkengine.h"
#include "virtualgrid.h"
#include "rasterengine.h"
#include <chrono>
#include <random>
#include <cmath>
#include <vector>

namespace {
struct Segment { int x1, y1, x2, y2; };
struct Circle { int cx, cy, r; };

double measureLines(const std::vector<Segment> &segs, int count,
                    void (*func)(int, int, int, int, IRasterTarget&),
                    VirtualGrid &grid)
{
    grid.clear();
    auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < count; ++i)
    {
        const auto &s = segs[i];
        func(s.x1, s.y1, s.x2, s.y2, grid);
    }
    auto t1 = std::chrono::steady_clock::now();
    volatile double sink = grid.checksum();
    (void)sink;
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

double measureCircles(const std::vector<Circle> &circles, int count, VirtualGrid &grid)
{
    grid.clear();
    auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < count; ++i)
    {
        const auto &c = circles[i];
        RasterEngine::bresenhamCircle(c.cx, c.cy, c.r, grid);
    }
    auto t1 = std::chrono::steady_clock::now();
    volatile double sink = grid.checksum();
    (void)sink;
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}
}

BenchmarkReport BenchmarkEngine::runFullBenchmark()
{
    BenchmarkReport report;
    VirtualGrid grid(501, 501);
    std::mt19937 rng(42);

    // 1. Генерация «веера» из 100 000 случайных отрезков во всех 8 октантах
    const int maxLines = 100000;
    std::vector<Segment> fanSegments(maxLines);
    std::uniform_real_distribution<double> angleDist(0.0, 2.0 * 3.14159265358979323846);
    std::uniform_real_distribution<double> lenDist(20.0, 220.0);

    for (int i = 0; i < maxLines; ++i)
    {
        double angle = angleDist(rng);
        double len = lenDist(rng);
        int x2 = static_cast<int>(std::round(len * std::cos(angle)));
        int y2 = static_cast<int>(std::round(len * std::sin(angle)));
        fanSegments[i] = {0, 0, x2, y2};
    }

    // 2. Генерация 50 000 случайных окружностей разного радиуса
    const int maxCircles = 50000;
    std::vector<Circle> circles(maxCircles);
    std::uniform_int_distribution<int> radDist(5, 180);
    std::uniform_int_distribution<int> centerDist(-50, 50);
    for (int i = 0; i < maxCircles; ++i)
    {
        circles[i] = {centerDist(rng), centerDist(rng), radDist(rng)};
    }

    // График 1: зависимость времени от количества примитивов
    ChartSeries sStep{"Пошаговый", QColor(220, 50, 50), {}};
    ChartSeries sDda{"ЦДА", QColor(230, 140, 20), {}};
    ChartSeries sBres{"Брезенхем (отр.)", QColor(30, 150, 50), {}};
    ChartSeries sWu{"Ву (сглаж.)", QColor(40, 90, 220), {}};
    ChartSeries sCastle{"Кастл-Питвей", QColor(150, 40, 190), {}};
    ChartSeries sCircle{"Брезенхем (окр.)", QColor(0, 150, 170), {}};

    std::vector<int> lineCounts = {20000, 40000, 60000, 80000, 100000};
    for (int cnt : lineCounts)
    {
        sStep.points.append(QPointF(cnt, measureLines(fanSegments, cnt, RasterEngine::stepByStepLine, grid)));
        sDda.points.append(QPointF(cnt, measureLines(fanSegments, cnt, RasterEngine::ddaLine, grid)));
        sBres.points.append(QPointF(cnt, measureLines(fanSegments, cnt, RasterEngine::bresenhamLine, grid)));
        sWu.points.append(QPointF(cnt, measureLines(fanSegments, cnt, RasterEngine::wuLine, grid)));
        sCastle.points.append(QPointF(cnt, measureLines(fanSegments, cnt, RasterEngine::castlePitewayLine, grid)));
    }

    std::vector<int> circleCounts = {10000, 20000, 30000, 40000, 50000};
    for (int cnt : circleCounts)
    {
        sCircle.points.append(QPointF(cnt, measureCircles(circles, cnt, grid)));
    }

    report.countSeries = {sStep, sDda, sBres, sWu, sCastle, sCircle};

    // График 2: зависимость времени от длины отрезка (20 000 отрезков на точку)
    ChartSeries lStep{"Пошаговый", QColor(220, 50, 50), {}};
    ChartSeries lDda{"ЦДА", QColor(230, 140, 20), {}};
    ChartSeries lBres{"Брезенхем", QColor(30, 150, 50), {}};
    ChartSeries lWu{"Ву", QColor(40, 90, 220), {}};
    ChartSeries lCastle{"Кастл-Питвей", QColor(150, 40, 190), {}};

    const int fixedCount = 20000;
    std::vector<int> lengths = {20, 60, 100, 150, 200};
    for (int len : lengths)
    {
        std::vector<Segment> fixedLenSegs(fixedCount);
        for (int i = 0; i < fixedCount; ++i)
        {
            double angle = angleDist(rng);
            fixedLenSegs[i] = {
                0, 0,
                static_cast<int>(std::round(len * std::cos(angle))),
                static_cast<int>(std::round(len * std::sin(angle)))
            };
        }
        lStep.points.append(QPointF(len, measureLines(fixedLenSegs, fixedCount, RasterEngine::stepByStepLine, grid)));
        lDda.points.append(QPointF(len, measureLines(fixedLenSegs, fixedCount, RasterEngine::ddaLine, grid)));
        lBres.points.append(QPointF(len, measureLines(fixedLenSegs, fixedCount, RasterEngine::bresenhamLine, grid)));
        lWu.points.append(QPointF(len, measureLines(fixedLenSegs, fixedCount, RasterEngine::wuLine, grid)));
        lCastle.points.append(QPointF(len, measureLines(fixedLenSegs, fixedCount, RasterEngine::castlePitewayLine, grid)));
    }

    report.lengthSeries = {lStep, lDda, lBres, lWu, lCastle};

    // Текстовый отчет по финальным точкам (100 000 отрезков и 50 000 окружностей)
    report.summaryText = QString(
                             "=== Результаты бенчмарка (чистый виртуальный растр без UI) ===\n"
                             "100 000 отрезков (все 8 октантов):\n"
                             "  • Пошаговый алгоритм:    %1 мс\n"
                             "  • Алгоритм ЦДА:          %2 мс\n"
                             "  • Алгоритм Брезенхема:   %3 мс\n"
                             "  • Алгоритм Ву (сглаж.):  %4 мс\n"
                             "  • Кастл-Питвей (отр.):   %5 мс\n"
                             "50 000 окружностей (разные радиусы):\n"
                             "  • Брезенхем (окружн.):   %6 мс"
                             ).arg(sStep.points.last().y(), 0, 'f', 2)
                             .arg(sDda.points.last().y(), 0, 'f', 2)
                             .arg(sBres.points.last().y(), 0, 'f', 2)
                             .arg(sWu.points.last().y(), 0, 'f', 2)
                             .arg(sCastle.points.last().y(), 0, 'f', 2)
                             .arg(sCircle.points.last().y(), 0, 'f', 2);

    return report;
}