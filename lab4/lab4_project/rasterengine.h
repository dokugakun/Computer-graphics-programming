#ifndef RASTERENGINE_H
#define RASTERENGINE_H

#include "irastertarget.h"

class RasterEngine
{
public:
    static void stepByStepLine(int x1, int y1, int x2, int y2, IRasterTarget &target);
    static void ddaLine(int x1, int y1, int x2, int y2, IRasterTarget &target);
    static void bresenhamLine(int x1, int y1, int x2, int y2, IRasterTarget &target);
    static void wuLine(int x1, int y1, int x2, int y2, IRasterTarget &target);
    static void bresenhamCircle(int cx, int cy, int r, IRasterTarget &target);
    static void castlePitewayLine(int x1, int y1, int x2, int y2, IRasterTarget &target);
    static void castlePitewayEllipse(int cx, int cy, int rx, int ry, IRasterTarget &target);
};

#endif // RASTERENGINE_H