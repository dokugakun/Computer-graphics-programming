#ifndef IMAGEBUFFER_H
#define IMAGEBUFFER_H

#include <QImage>
#include <vector>
#include <cstdint>
#include <algorithm>

enum class PaddingMode {
    Clamp,
    Reflect
};

class ImageBuffer {
public:
    ImageBuffer() : m_width(0), m_height(0) {}

    ImageBuffer(int width, int height)
        : m_width(width), m_height(height), m_data(width * height * 3, 0) {}

    static ImageBuffer fromQImage(const QImage& img) {
        QImage conv = img.convertToFormat(QImage::Format_RGB888);
        ImageBuffer buf(conv.width(), conv.height());
        uint8_t* dst = buf.data();
        int w = conv.width();
        int h = conv.height();

        for (int y = 0; y < h; ++y) {
            const uint8_t* srcLine = conv.constScanLine(y);
            std::copy(srcLine, srcLine + w * 3, dst + y * w * 3);
        }
        return buf;
    }

    QImage toQImage() const {
        if (isEmpty()) return QImage();
        QImage img(m_width, m_height, QImage::Format_RGB888);
        const uint8_t* src = m_data.data();

        for (int y = 0; y < m_height; ++y) {
            uint8_t* dstLine = img.scanLine(y);
            std::copy(src + y * m_width * 3, src + (y + 1) * m_width * 3, dstLine);
        }
        return img;
    }

    int width() const { return m_width; }
    int height() const { return m_height; }
    bool isEmpty() const { return m_width == 0 || m_height == 0; }

    uint8_t* data() { return m_data.data(); }
    const uint8_t* data() const { return m_data.data(); }

    inline uint8_t& at(int x, int y, int c) {
        return m_data[(y * m_width + x) * 3 + c];
    }
    inline uint8_t at(int x, int y, int c) const {
        return m_data[(y * m_width + x) * 3 + c];
    }

    inline uint8_t getPixelPadded(int x, int y, int c, PaddingMode mode) const {
        int px = mapCoord(x, m_width, mode);
        int py = mapCoord(y, m_height, mode);
        return m_data[(py * m_width + px) * 3 + c];
    }

private:
    int m_width;
    int m_height;
    std::vector<uint8_t> m_data;

    static inline int mapCoord(int coord, int maxDim, PaddingMode mode) {
        if (coord >= 0 && coord < maxDim) return coord;
        if (maxDim <= 1) return 0;

        if (mode == PaddingMode::Clamp) {
            return std::clamp(coord, 0, maxDim - 1);
        } else {
            while (coord < 0 || coord >= maxDim) {
                if (coord < 0) coord = -coord;
                if (coord >= maxDim) coord = 2 * maxDim - 2 - coord;
            }
            return std::clamp(coord, 0, maxDim - 1);
        }
    }
};

#endif // IMAGEBUFFER_H