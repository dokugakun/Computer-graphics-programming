#ifndef VIRTUALGRID_H
#define VIRTUALGRID_H

#include "irastertarget.h"
#include <vector>
#include <cstdint>

class VirtualGrid : public IRasterTarget
{
public:
    VirtualGrid(int width, int height);

    void setPixel(int x, int y, double intensity) override;
    double getPixel(int x, int y) const;
    void clear();

    int width() const { return m_width; }
    int height() const { return m_height; }
    int minX() const { return -m_originX; }
    int maxX() const { return m_width - m_originX - 1; }
    int minY() const { return -m_originY; }
    int maxY() const { return m_height - m_originY - 1; }

    uint64_t filledPixelCount() const;
    double checksum() const;

private:
    int m_width;
    int m_height;
    int m_originX;
    int m_originY;
    std::vector<double> m_pixels;
};

#endif // VIRTUALGRID_H