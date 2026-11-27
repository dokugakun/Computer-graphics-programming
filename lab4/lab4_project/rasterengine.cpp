#include "rasterengine.h"
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <string>

void RasterEngine::stepByStepLine(int x1, int y1, int x2, int y2, IRasterTarget &target)
{
    int dx = x2 - x1;
    int dy = y2 - y1;

    if (dx == 0 && dy == 0)
    {
        target.setPixel(x1, y1, 1.0);
        return;
    }

    if (std::abs(dx) >= std::abs(dy))
    {
        if (x1 > x2)
        {
            std::swap(x1, x2);
            std::swap(y1, y2);
        }
        double k = static_cast<double>(y2 - y1) / static_cast<double>(x2 - x1);
        double b = y1 - k * x1;
        for (int x = x1; x <= x2; ++x)
        {
            int y = static_cast<int>(std::round(k * x + b));
            target.setPixel(x, y, 1.0);
        }
    }
    else
    {
        if (y1 > y2)
        {
            std::swap(x1, x2);
            std::swap(y1, y2);
        }
        double invK = static_cast<double>(x2 - x1) / static_cast<double>(y2 - y1);
        double b = x1 - invK * y1;
        for (int y = y1; y <= y2; ++y)
        {
            int x = static_cast<int>(std::round(invK * y + b));
            target.setPixel(x, y, 1.0);
        }
    }
}

void RasterEngine::ddaLine(int x1, int y1, int x2, int y2, IRasterTarget &target)
{
    int dx = x2 - x1;
    int dy = y2 - y1;
    int steps = std::max(std::abs(dx), std::abs(dy));

    if (steps == 0)
    {
        target.setPixel(x1, y1, 1.0);
        return;
    }

    double xInc = static_cast<double>(dx) / steps;
    double yInc = static_cast<double>(dy) / steps;
    double x = static_cast<double>(x1);
    double y = static_cast<double>(y1);

    for (int i = 0; i <= steps; ++i)
    {
        target.setPixel(static_cast<int>(std::round(x)),
                        static_cast<int>(std::round(y)), 1.0);
        x += xInc;
        y += yInc;
    }
}

void RasterEngine::bresenhamLine(int x1, int y1, int x2, int y2, IRasterTarget &target)
{
    int dx = std::abs(x2 - x1);
    int dy = std::abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    int err = dx - dy;

    while (true)
    {
        target.setPixel(x1, y1, 1.0);
        if (x1 == x2 && y1 == y2)
        {
            break;
        }
        int e2 = err << 1;
        if (e2 > -dy)
        {
            err -= dy;
            x1 += sx;
        }
        if (e2 < dx)
        {
            err += dx;
            y1 += sy;
        }
    }
}

void RasterEngine::wuLine(int x1, int y1, int x2, int y2, IRasterTarget &target)
{
    bool steep = std::abs(y2 - y1) > std::abs(x2 - x1);
    if (steep)
    {
        std::swap(x1, y1);
        std::swap(x2, y2);
    }
    if (x1 > x2)
    {
        std::swap(x1, x2);
        std::swap(y1, y2);
    }

    auto plot = [&](int x, int y, double c) {
        if (steep)
            target.setPixel(y, x, c);
        else
            target.setPixel(x, y, c);
    };

    int dx = x2 - x1;
    int dy = y2 - y1;
    if (dx == 0)
    {
        plot(x1, y1, 1.0);
        return;
    }

    double gradient = static_cast<double>(dy) / static_cast<double>(dx);
    plot(x1, y1, 1.0);

    double intery = y1 + gradient;
    for (int x = x1 + 1; x < x2; ++x)
    {
        int iy = static_cast<int>(std::floor(intery));
        double frac = intery - iy;
        plot(x, iy, 1.0 - frac);
        plot(x, iy + 1, frac);
        intery += gradient;
    }

    plot(x2, y2, 1.0);
}

void RasterEngine::bresenhamCircle(int cx, int cy, int r, IRasterTarget &target)
{
    if (r < 0) return;
    if (r == 0)
    {
        target.setPixel(cx, cy, 1.0);
        return;
    }

    auto plot8 = [&](int x, int y) {
        target.setPixel(cx + x, cy + y, 1.0);
        target.setPixel(cx - x, cy + y, 1.0);
        target.setPixel(cx + x, cy - y, 1.0);
        target.setPixel(cx - x, cy - y, 1.0);
        target.setPixel(cx + y, cy + x, 1.0);
        target.setPixel(cx - y, cy + x, 1.0);
        target.setPixel(cx + y, cy - x, 1.0);
        target.setPixel(cx - y, cy - x, 1.0);
    };

    int x = 0;
    int y = r;
    int d = 3 - 2 * r;

    while (x <= y)
    {
        plot8(x, y);
        if (d < 0)
        {
            d += 4 * x + 6;
        }
        else
        {
            d += 4 * (x - y) + 10;
            --y;
        }
        ++x;
    }
}

void RasterEngine::castlePitewayLine(int x1, int y1, int x2, int y2, IRasterTarget &target)
{
    int dx = std::abs(x2 - x1);
    int dy = std::abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    bool steep = dy > dx;
    if (steep)
    {
        std::swap(dx, dy);
    }

    target.setPixel(x1, y1, 1.0);
    if (dx == 0) return;

    auto stepStraight = [&](int &x, int &y) {
        if (steep) y += sy;
        else x += sx;
        target.setPixel(x, y, 1.0);
    };

    auto stepDiag = [&](int &x, int &y) {
        x += sx;
        y += sy;
        target.setPixel(x, y, 1.0);
    };

    int cx = x1;
    int cy = y1;

    if (dy == 0)
    {
        for (int i = 0; i < dx; ++i) stepStraight(cx, cy);
        return;
    }
    if (dx == dy)
    {
        for (int i = 0; i < dx; ++i) stepDiag(cx, cy);
        return;
    }

    int a = dx - dy;
    int b = dy;
    std::string m1 = "s";
    std::string m2 = "d";

    while (a != b)
    {
        if (a > b)
        {
            a -= b;
            std::string rev = m2;
            std::reverse(rev.begin(), rev.end());
            m2 = m1 + rev;
        }
        else
        {
            b -= a;
            std::string rev = m1;
            std::reverse(rev.begin(), rev.end());
            m1 = m2 + rev;
        }
    }

    std::string revM1 = m1;
    std::reverse(revM1.begin(), revM1.end());
    std::string pattern = m2 + revM1;

    for (int repeat = 0; repeat < a; ++repeat)
    {
        for (char move : pattern)
        {
            if (move == 's') stepStraight(cx, cy);
            else stepDiag(cx, cy);
        }
    }
}

void RasterEngine::castlePitewayEllipse(int cx, int cy, int rx, int ry, IRasterTarget &target)
{
    if (rx < 0 || ry < 0) return;
    if (rx == 0 && ry == 0)
    {
        target.setPixel(cx, cy, 1.0);
        return;
    }
    if (rx == 0)
    {
        bresenhamLine(cx, cy - ry, cx, cy + ry, target);
        return;
    }
    if (ry == 0)
    {
        bresenhamLine(cx - rx, cy, cx + rx, cy, target);
        return;
    }

    auto plot4 = [&](long long x, long long y) {
        target.setPixel(cx + static_cast<int>(x), cy + static_cast<int>(y), 1.0);
        target.setPixel(cx - static_cast<int>(x), cy + static_cast<int>(y), 1.0);
        target.setPixel(cx + static_cast<int>(x), cy - static_cast<int>(y), 1.0);
        target.setPixel(cx - static_cast<int>(x), cy - static_cast<int>(y), 1.0);
    };

    long long a = rx;
    long long b = ry;
    long long a2 = a * a;
    long long b2 = b * b;

    long long x = 0;
    long long y = b;
    long long dx = 0;
    long long dy = 2 * a2 * y;

    // Область 1 (наклон касательной |dy/dx| < 1), умножено на 4 для чистой целочисленности
    long long d1 = 4 * b2 - 4 * a2 * b + a2;
    while (dx < dy)
    {
        plot4(x, y);
        ++x;
        dx += 2 * b2;
        if (d1 < 0)
        {
            d1 += 4 * dx + 4 * b2;
        }
        else
        {
            --y;
            dy -= 2 * a2;
            d1 += 4 * dx - 4 * dy + 4 * b2;
        }
    }

    // Область 2 (наклон касательной |dy/dx| >= 1)
    long long d2 = b2 * (2 * x + 1) * (2 * x + 1) + 4 * a2 * (y - 1) * (y - 1) - 4 * a2 * b2;
    while (y >= 0)
    {
        plot4(x, y);
        --y;
        dy -= 2 * a2;
        if (d2 > 0)
        {
            d2 += 4 * a2 - 4 * dy;
        }
        else
        {
            ++x;
            dx += 2 * b2;
            d2 += 4 * dx - 4 * dy + 4 * a2;
        }
    }
}