#ifndef POLYGONCLIPPER_H
#define POLYGONCLIPPER_H

#include "geometry.h"

class PolygonClipper
{
public:
    // Обобщённый алгоритм Уайлера-Атертона (вогнутые многоугольники, дыры, распад на части, вырожденные случаи)
    static Geom::Polygon2D clipWeilerAtherton(const Geom::Polygon2D &subject,
                                              const Geom::Polygon2D &clipper);

    // Вспомогательная проверка положения точки относительно многоугольника с дырами
    static int classifyPointInPolygon(const Geom::Point2D &pt, const Geom::Polygon2D &poly);
};

#endif // POLYGONCLIPPER_H