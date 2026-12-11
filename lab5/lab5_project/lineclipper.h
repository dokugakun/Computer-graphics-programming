#ifndef LINECLIPPER_H
#define LINECLIPPER_H

#include "geometry.h"

class LineClipper
{
public:
    // Быстрая отбраковка по габаритам (AABB) на базе битовых масок
    static inline bool rejectByAABB(const Geom::Rect2D &segBox, const Geom::Rect2D &win)
    {
        uint8_t mask = 0;
        if (segBox.xmax < win.xmin - Geom::EPS) mask |= 1u;
        if (segBox.xmin > win.xmax + Geom::EPS) mask |= 2u;
        if (segBox.ymax < win.ymin - Geom::EPS) mask |= 4u;
        if (segBox.ymin > win.ymax + Geom::EPS) mask |= 8u;
        return mask != 0;
    }

    // Структурный алгоритм Сазерленда-Коэна (с epsilon = 1e-7 и подсчетом операций)
    static bool clipSutherlandCohen(const Geom::Segment2D &seg,
                                    const Geom::Rect2D &win,
                                    Geom::Segment2D &out,
                                    Geom::OpStats &stats,
                                    bool useAABBPreFilter = true);

    // Параметрический алгоритм Лианга-Барски — Вариант 11 (с epsilon = 1e-7 и подсчетом операций)
    static bool clipLiangBarsky(const Geom::Segment2D &seg,
                                const Geom::Rect2D &win,
                                Geom::Segment2D &out,
                                Geom::OpStats &stats,
                                bool useAABBPreFilter = true);

private:
    static inline uint8_t computeOutCode(double x, double y, const Geom::Rect2D &win)
    {
        uint8_t code = 0;
        if (x < win.xmin - Geom::EPS) code |= 1u; // LEFT
        else if (x > win.xmax + Geom::EPS) code |= 2u; // RIGHT
        if (y < win.ymin - Geom::EPS) code |= 4u; // BOTTOM
        else if (y > win.ymax + Geom::EPS) code |= 8u; // TOP
        return code;
    }
};

#endif // LINECLIPPER_H