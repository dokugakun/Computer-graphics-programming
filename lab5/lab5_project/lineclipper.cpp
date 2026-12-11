#include "lineclipper.h"
#include <cmath>

bool LineClipper::clipSutherlandCohen(const Geom::Segment2D &seg,
                                      const Geom::Rect2D &win,
                                      Geom::Segment2D &out,
                                      Geom::OpStats &stats,
                                      bool useAABBPreFilter)
{
    stats.totalSegments++;
    if (useAABBPreFilter && rejectByAABB(seg.aabb, win))
    {
        stats.rejectedByAABB++;
        return false;
    }

    double x1 = seg.p1.x, y1 = seg.p1.y;
    double x2 = seg.p2.x, y2 = seg.p2.y;

    uint8_t c1 = computeOutCode(x1, y1, win);
    uint8_t c2 = computeOutCode(x2, y2, win);

    for (int iter = 0; iter < 8; ++iter)
    {
        if ((c1 | c2) == 0)
        {
            out = Geom::Segment2D(x1, y1, x2, y2);
            stats.visibleSegments++;
            return true;
        }
        if ((c1 & c2) != 0)
        {
            return false;
        }

        uint8_t outCode = c1 ? c1 : c2;
        double x = 0.0, y = 0.0;
        double dx = x2 - x1;
        double dy = y2 - y1;

        if (outCode & 8u) // TOP
        {
            if (std::abs(dy) <= Geom::EPS) return false;
            x = x1 + dx * (win.ymax - y1) / dy;
            y = win.ymax;
            stats.multiplications++;
            stats.divisions++;
        }
        else if (outCode & 4u) // BOTTOM
        {
            if (std::abs(dy) <= Geom::EPS) return false;
            x = x1 + dx * (win.ymin - y1) / dy;
            y = win.ymin;
            stats.multiplications++;
            stats.divisions++;
        }
        else if (outCode & 2u) // RIGHT
        {
            if (std::abs(dx) <= Geom::EPS) return false;
            y = y1 + dy * (win.xmax - x1) / dx;
            x = win.xmax;
            stats.multiplications++;
            stats.divisions++;
        }
        else if (outCode & 1u) // LEFT
        {
            if (std::abs(dx) <= Geom::EPS) return false;
            y = y1 + dy * (win.xmin - x1) / dx;
            x = win.xmin;
            stats.multiplications++;
            stats.divisions++;
        }

        if (outCode == c1)
        {
            x1 = x; y1 = y;
            c1 = computeOutCode(x1, y1, win);
        }
        else
        {
            x2 = x; y2 = y;
            c2 = computeOutCode(x2, y2, win);
        }
    }

    return false;
}

bool LineClipper::clipLiangBarsky(const Geom::Segment2D &seg,
                                  const Geom::Rect2D &win,
                                  Geom::Segment2D &out,
                                  Geom::OpStats &stats,
                                  bool useAABBPreFilter)
{
    stats.totalSegments++;
    if (useAABBPreFilter && rejectByAABB(seg.aabb, win))
    {
        stats.rejectedByAABB++;
        return false;
    }

    double dx = seg.p2.x - seg.p1.x;
    double dy = seg.p2.y - seg.p1.y;

    double p[4] = { -dx, dx, -dy, dy };
    double q[4] = {
        seg.p1.x - win.xmin,
        win.xmax - seg.p1.x,
        seg.p1.y - win.ymin,
        win.ymax - seg.p1.y
    };

    double t0 = 0.0;
    double t1 = 1.0;

    for (int i = 0; i < 4; ++i)
    {
        if (std::abs(p[i]) <= Geom::EPS)
        {
            // Отрезок параллелен границе (или имеет нулевую длину)
            if (q[i] < -Geom::EPS)
            {
                return false;
            }
        }
        else
        {
            double r = q[i] / p[i];
            stats.divisions++;

            if (p[i] < 0.0)
            {
                if (r > t1 + Geom::EPS) return false;
                if (r > t0) t0 = r;
            }
            else
            {
                if (r < t0 - Geom::EPS) return false;
                if (r < t1) t1 = r;
            }
        }
    }

    if (t0 > t1 + Geom::EPS)
    {
        return false;
    }

    double nx1 = seg.p1.x, ny1 = seg.p1.y;
    double nx2 = seg.p2.x, ny2 = seg.p2.y;

    if (t0 > Geom::EPS)
    {
        nx1 = seg.p1.x + t0 * dx;
        ny1 = seg.p1.y + t0 * dy;
        stats.multiplications += 2;
    }
    if (t1 < 1.0 - Geom::EPS)
    {
        nx2 = seg.p1.x + t1 * dx;
        ny2 = seg.p1.y + t1 * dy;
        stats.multiplications += 2;
    }

    out = Geom::Segment2D(nx1, ny1, nx2, ny2);
    stats.visibleSegments++;
    return true;
}