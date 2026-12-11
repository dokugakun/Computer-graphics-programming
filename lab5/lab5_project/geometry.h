#ifndef GEOMETRY_H
#define GEOMETRY_H

#include <cmath>
#include <cstdint>
#include <algorithm>
#include <vector>

namespace Geom
{
constexpr double EPS = 1e-7;
constexpr double PI = 3.14159265358979323846;

inline bool eq(double a, double b) { return std::abs(a - b) <= EPS; }
inline bool lt(double a, double b) { return a < b - EPS; }
inline bool le(double a, double b) { return a <= b + EPS; }
inline bool gt(double a, double b) { return a > b + EPS; }
inline bool ge(double a, double b) { return a >= b - EPS; }

struct Point2D
{
    double x = 0.0;
    double y = 0.0;
};

struct Rect2D
{
    double xmin = 0.0;
    double ymin = 0.0;
    double xmax = 0.0;
    double ymax = 0.0;

    bool isValid() const { return le(xmin, xmax) && le(ymin, ymax); }
    double width() const { return xmax - xmin; }
    double height() const { return ymax - ymin; }

    bool intersects(const Rect2D &o) const
    {
        return !(lt(xmax, o.xmin) || gt(xmin, o.xmax) ||
                 lt(ymax, o.ymin) || gt(ymin, o.ymax));
    }

    bool containsPoint(const Point2D &p) const
    {
        return ge(p.x, xmin) && le(p.x, xmax) && ge(p.y, ymin) && le(p.y, ymax);
    }
};

struct Segment2D
{
    Point2D p1;
    Point2D p2;
    Rect2D aabb;

    Segment2D() = default;
    Segment2D(double x1, double y1, double x2, double y2)
        : p1{x1, y1}, p2{x2, y2}
    {
        updateAABB();
    }

    void updateAABB()
    {
        aabb.xmin = std::min(p1.x, p2.x);
        aabb.xmax = std::max(p1.x, p2.x);
        aabb.ymin = std::min(p1.y, p2.y);
        aabb.ymax = std::max(p1.y, p2.y);
    }
};

using Ring2D = std::vector<Point2D>;
// Внешние контуры — против часовой стрелки (CCW), дыры — по часовой (CW)
using Polygon2D = std::vector<Ring2D>;

struct OpStats
{
    uint64_t multiplications = 0;
    uint64_t divisions = 0;
    uint64_t totalSegments = 0;
    uint64_t rejectedByAABB = 0;
    uint64_t visibleSegments = 0;
    double elapsedMs = 0.0;
};

inline double signedArea(const Ring2D &ring)
{
    double area = 0.0;
    size_t n = ring.size();
    for (size_t i = 0; i < n; ++i)
    {
        const Point2D &a = ring[i];
        const Point2D &b = ring[(i + 1) % n];
        area += (a.x * b.y - b.x * a.y);
    }
    return 0.5 * area;
}

inline Ring2D rectToRingCCW(const Rect2D &r)
{
    return {
        {r.xmin, r.ymin},
        {r.xmax, r.ymin},
        {r.xmax, r.ymax},
        {r.xmin, r.ymax}
    };
}
} // namespace Geom

#endif // GEOMETRY_H