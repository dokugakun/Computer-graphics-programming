#ifndef IMAGEPROCESSOR_H
#define IMAGEPROCESSOR_H

#include "imagebuffer.h"
#include <array>
#include <vector>

struct HistogramData {
    std::array<int, 256> r{};
    std::array<int, 256> g{};
    std::array<int, 256> b{};
    std::array<int, 256> lum{};
    int maxCount = 1;
};

class ImageProcessor {
public:
    static HistogramData computeHistogram(const ImageBuffer& src);

    static ImageBuffer linearContrast(const ImageBuffer& src);

    static ImageBuffer equalizeHistogramRGB(const ImageBuffer& src);

    static ImageBuffer equalizeHistogramHSV(const ImageBuffer& src);

    static ImageBuffer applyCLAHE(const ImageBuffer& src, int gridSize = 8, double clipLimit = 2.5);

    static ImageBuffer sharpenLaplacian(const ImageBuffer& src, PaddingMode padMode, bool use8Neighbors, double strength);

    static ImageBuffer unsharpMasking(const ImageBuffer& src, PaddingMode padMode, int radius, double sigma, double amount);

    static ImageBuffer gaussianBlurSeparable(const ImageBuffer& src, PaddingMode padMode, int radius, double sigma);

private:
    static void rgbToHsv(uint8_t r, uint8_t g, uint8_t b, double& h, double& s, double& v);
    static void hsvToRgb(double h, double s, double v, uint8_t& r, uint8_t& g, uint8_t& b);
};

#endif // IMAGEPROCESSOR_H