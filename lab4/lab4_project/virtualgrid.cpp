#include "virtualgrid.h"
#include <algorithm>

VirtualGrid::VirtualGrid(int width, int height)
    : m_width(width),
    m_height(height),
    m_originX(width / 2),
    m_originY(height / 2),
    m_pixels(static_cast<size_t>(width) * static_cast<size_t>(height), 0.0)
{
}

void VirtualGrid::setPixel(int x, int y, double intensity)
{
    int ix = x + m_originX;
    int iy = y + m_originY;
    if (ix < 0 || ix >= m_width || iy < 0 || iy >= m_height)
    {
        return;
    }
    if (intensity < 0.0) intensity = 0.0;
    if (intensity > 1.0) intensity = 1.0;

    double &cell = m_pixels[static_cast<size_t>(iy) * m_width + ix];
    if (intensity > cell)
    {
        cell = intensity;
    }
}

double VirtualGrid::getPixel(int x, int y) const
{
    int ix = x + m_originX;
    int iy = y + m_originY;
    if (ix < 0 || ix >= m_width || iy < 0 || iy >= m_height)
    {
        return 0.0;
    }
    return m_pixels[static_cast<size_t>(iy) * m_width + ix];
}

void VirtualGrid::clear()
{
    std::fill(m_pixels.begin(), m_pixels.end(), 0.0);
}

uint64_t VirtualGrid::filledPixelCount() const
{
    uint64_t count = 0;
    for (double v : m_pixels)
    {
        if (v > 0.0) ++count;
    }
    return count;
}

double VirtualGrid::checksum() const
{
    double sum = 0.0;
    for (double v : m_pixels)
    {
        sum += v;
    }
    return sum;
}