#include "imageprocessor.h"
#include <cmath>
#include <thread>
#include <algorithm>

template <typename Func>
void parallelForRows(int height, Func func) {
    unsigned int numThreads = std::thread::hardware_concurrency();
    if (numThreads == 0) numThreads = 4;
    if (height < static_cast<int>(numThreads)) numThreads = 1;

    std::vector<std::thread> threads;
    int rowsPerThread = height / numThreads;

    for (unsigned int t = 0; t < numThreads; ++t) {
        int startY = t * rowsPerThread;
        int endY = (t == numThreads - 1) ? height : startY + rowsPerThread;
        threads.emplace_back([startY, endY, &func]() {
            for (int y = startY; y < endY; ++y) {
                func(y);
            }
        });
    }
    for (auto& th : threads) {
        if (th.joinable()) th.join();
    }
}

HistogramData ImageProcessor::computeHistogram(const ImageBuffer& src) {
    HistogramData hist;
    if (src.isEmpty()) return hist;

    int totalPixels = src.width() * src.height();
    const uint8_t* ptr = src.data();

    for (int i = 0; i < totalPixels; ++i) {
        uint8_t r = ptr[i * 3 + 0];
        uint8_t g = ptr[i * 3 + 1];
        uint8_t b = ptr[i * 3 + 2];
        uint8_t l = static_cast<uint8_t>(std::clamp(0.299 * r + 0.587 * g + 0.114 * b, 0.0, 255.0));

        hist.r[r]++;
        hist.g[g]++;
        hist.b[b]++;
        hist.lum[l]++;
    }

    int maxVal = 1;
    for (int i = 0; i < 256; ++i) {
        maxVal = std::max({maxVal, hist.r[i], hist.g[i], hist.b[i], hist.lum[i]});
    }
    hist.maxCount = maxVal;
    return hist;
}

ImageBuffer ImageProcessor::linearContrast(const ImageBuffer& src) {
    if (src.isEmpty()) return src;
    ImageBuffer dst(src.width(), src.height());

    int totalPixels = src.width() * src.height();
    const uint8_t* sPtr = src.data();
    uint8_t* dPtr = dst.data();

    uint8_t minVal[3] = {255, 255, 255};
    uint8_t maxVal[3] = {0, 0, 0};

    for (int i = 0; i < totalPixels; ++i) {
        for (int c = 0; c < 3; ++c) {
            uint8_t v = sPtr[i * 3 + c];
            if (v < minVal[c]) minVal[c] = v;
            if (v > maxVal[c]) maxVal[c] = v;
        }
    }

    uint8_t lut[3][256];
    for (int c = 0; c < 3; ++c) {
        int diff = maxVal[c] - minVal[c];
        for (int val = 0; val < 256; ++val) {
            if (diff == 0) {
                lut[c][val] = static_cast<uint8_t>(val);
            } else {
                lut[c][val] = static_cast<uint8_t>(
                    std::clamp((val - minVal[c]) * 255.0 / diff, 0.0, 255.0)
                    );
            }
        }
    }

    int w = src.width();
    parallelForRows(src.height(), [&](int y) {
        for (int x = 0; x < w; ++x) {
            int idx = (y * w + x) * 3;
            dPtr[idx + 0] = lut[0][sPtr[idx + 0]];
            dPtr[idx + 1] = lut[1][sPtr[idx + 1]];
            dPtr[idx + 2] = lut[2][sPtr[idx + 2]];
        }
    });

    return dst;
}

ImageBuffer ImageProcessor::equalizeHistogramRGB(const ImageBuffer& src) {
    if (src.isEmpty()) return src;
    ImageBuffer dst(src.width(), src.height());

    HistogramData hist = computeHistogram(src);
    int totalPixels = src.width() * src.height();

    uint8_t lut[3][256];
    const std::array<int, 256>* channels[3] = {&hist.r, &hist.g, &hist.b};

    for (int c = 0; c < 3; ++c) {
        int cdf = 0;
        int cdfMin = 0;
        for (int i = 0; i < 256; ++i) {
            cdf += (*channels[c])[i];
            if (cdfMin == 0 && cdf > 0) cdfMin = cdf;
            if (totalPixels > cdfMin) {
                lut[c][i] = static_cast<uint8_t>(
                    std::clamp(std::round((cdf - cdfMin) * 255.0 / (totalPixels - cdfMin)), 0.0, 255.0)
                    );
            } else {
                lut[c][i] = static_cast<uint8_t>(i);
            }
        }
    }

    const uint8_t* sPtr = src.data();
    uint8_t* dPtr = dst.data();
    int w = src.width();

    parallelForRows(src.height(), [&](int y) {
        for (int x = 0; x < w; ++x) {
            int idx = (y * w + x) * 3;
            dPtr[idx + 0] = lut[0][sPtr[idx + 0]];
            dPtr[idx + 1] = lut[1][sPtr[idx + 1]];
            dPtr[idx + 2] = lut[2][sPtr[idx + 2]];
        }
    });

    return dst;
}

void ImageProcessor::rgbToHsv(uint8_t r, uint8_t g, uint8_t b, double& h, double& s, double& v) {
    double rd = r / 255.0;
    double gd = g / 255.0;
    double bd = b / 255.0;

    double cmax = std::max({rd, gd, bd});
    double cmin = std::min({rd, gd, bd});
    double delta = cmax - cmin;

    if (delta < 1e-6) {
        h = 0.0;
    } else if (cmax == rd) {
        h = 60.0 * std::fmod(((gd - bd) / delta), 6.0);
        if (h < 0.0) h += 360.0;
    } else if (cmax == gd) {
        h = 60.0 * (((bd - rd) / delta) + 2.0);
    } else {
        h = 60.0 * (((rd - gd) / delta) + 4.0);
    }

    s = (cmax < 1e-6) ? 0.0 : (delta / cmax);
    v = cmax;
}

void ImageProcessor::hsvToRgb(double h, double s, double v, uint8_t& r, uint8_t& g, uint8_t& b) {
    double c = v * s;
    double x = c * (1.0 - std::fabs(std::fmod(h / 60.0, 2.0) - 1.0));
    double m = v - c;

    double rd = 0.0, gd = 0.0, bd = 0.0;
    if (h >= 0.0 && h < 60.0)       { rd = c; gd = x; bd = 0; }
    else if (h >= 60.0 && h < 120.0){ rd = x; gd = c; bd = 0; }
    else if (h >= 120.0 && h < 180.0){ rd = 0; gd = c; bd = x; }
    else if (h >= 180.0 && h < 240.0){ rd = 0; gd = x; bd = c; }
    else if (h >= 240.0 && h < 300.0){ rd = x; gd = 0; bd = c; }
    else                             { rd = c; gd = 0; bd = x; }

    r = static_cast<uint8_t>(std::clamp(std::round((rd + m) * 255.0), 0.0, 255.0));
    g = static_cast<uint8_t>(std::clamp(std::round((gd + m) * 255.0), 0.0, 255.0));
    b = static_cast<uint8_t>(std::clamp(std::round((bd + m) * 255.0), 0.0, 255.0));
}

ImageBuffer ImageProcessor::equalizeHistogramHSV(const ImageBuffer& src) {
    if (src.isEmpty()) return src;
    int w = src.width();
    int h = src.height();
    int totalPixels = w * h;

    std::vector<double> H(totalPixels), S(totalPixels);
    std::vector<uint8_t> V(totalPixels);
    std::array<int, 256> vHist{};

    const uint8_t* sPtr = src.data();

    for (int i = 0; i < totalPixels; ++i) {
        double hv, sv, vv;
        rgbToHsv(sPtr[i * 3 + 0], sPtr[i * 3 + 1], sPtr[i * 3 + 2], hv, sv, vv);
        H[i] = hv;
        S[i] = sv;
        uint8_t vInt = static_cast<uint8_t>(std::clamp(std::round(vv * 255.0), 0.0, 255.0));
        V[i] = vInt;
        vHist[vInt]++;
    }

    uint8_t vLut[256];
    int cdf = 0, cdfMin = 0;
    for (int i = 0; i < 256; ++i) {
        cdf += vHist[i];
        if (cdfMin == 0 && cdf > 0) cdfMin = cdf;
        if (totalPixels > cdfMin) {
            vLut[i] = static_cast<uint8_t>(
                std::clamp(std::round((cdf - cdfMin) * 255.0 / (totalPixels - cdfMin)), 0.0, 255.0)
                );
        } else {
            vLut[i] = static_cast<uint8_t>(i);
        }
    }

    ImageBuffer dst(w, h);
    uint8_t* dPtr = dst.data();

    parallelForRows(h, [&](int y) {
        for (int x = 0; x < w; ++x) {
            int i = y * w + x;
            double newV = vLut[V[i]] / 255.0;
            hsvToRgb(H[i], S[i], newV, dPtr[i * 3 + 0], dPtr[i * 3 + 1], dPtr[i * 3 + 2]);
        }
    });

    return dst;
}

ImageBuffer ImageProcessor::applyCLAHE(const ImageBuffer& src, int gridSize, double clipLimit) {
    if (src.isEmpty()) return src;
    int w = src.width();
    int h = src.height();
    int totalPixels = w * h;

    std::vector<double> H(totalPixels), S(totalPixels);
    std::vector<uint8_t> V(totalPixels);
    const uint8_t* sPtr = src.data();

    parallelForRows(h, [&](int y) {
        for (int x = 0; x < w; ++x) {
            int i = y * w + x;
            double hv, sv, vv;
            rgbToHsv(sPtr[i * 3 + 0], sPtr[i * 3 + 1], sPtr[i * 3 + 2], hv, sv, vv);
            H[i] = hv;
            S[i] = sv;
            V[i] = static_cast<uint8_t>(std::clamp(std::round(vv * 255.0), 0.0, 255.0));
        }
    });

    int tilesX = std::max(1, gridSize);
    int tilesY = std::max(1, gridSize);
    double tileW = static_cast<double>(w) / tilesX;
    double tileH = static_cast<double>(h) / tilesY;

    std::vector<std::array<uint8_t, 256>> tileLUTs(tilesX * tilesY);

    for (int ty = 0; ty < tilesY; ++ty) {
        for (int tx = 0; tx < tilesX; ++tx) {
            int startX = static_cast<int>(tx * tileW);
            int endX   = (tx == tilesX - 1) ? w : static_cast<int>((tx + 1) * tileW);
            int startY = static_cast<int>(ty * tileH);
            int endY   = (ty == tilesY - 1) ? h : static_cast<int>((ty + 1) * tileH);

            int tilePixels = std::max(1, (endX - startX) * (endY - startY));
            std::array<int, 256> hist{};

            for (int y = startY; y < endY; ++y) {
                for (int x = startX; x < endX; ++x) {
                    hist[V[y * w + x]]++;
                }
            }

            int limit = std::max(1, static_cast<int>(clipLimit * tilePixels / 256.0));
            int excess = 0;
            for (int i = 0; i < 256; ++i) {
                if (hist[i] > limit) {
                    excess += (hist[i] - limit);
                    hist[i] = limit;
                }
            }

            int redistBatch = excess / 256;
            int residual = excess % 256;
            for (int i = 0; i < 256; ++i) {
                hist[i] += redistBatch;
                if (i < residual) hist[i]++;
            }

            int cdf = 0;
            auto& lut = tileLUTs[ty * tilesX + tx];
            for (int i = 0; i < 256; ++i) {
                cdf += hist[i];
                lut[i] = static_cast<uint8_t>(std::clamp(std::round(cdf * 255.0 / tilePixels), 0.0, 255.0));
            }
        }
    }

    ImageBuffer dst(w, h);
    uint8_t* dPtr = dst.data();

    parallelForRows(h, [&](int y) {
        double fy = (y + 0.5) / tileH - 0.5;
        int ty1 = std::clamp(static_cast<int>(std::floor(fy)), 0, tilesY - 1);
        int ty2 = std::clamp(ty1 + 1, 0, tilesY - 1);
        double wy = std::clamp(fy - ty1, 0.0, 1.0);

        for (int x = 0; x < w; ++x) {
            double fx = (x + 0.5) / tileW - 0.5;
            int tx1 = std::clamp(static_cast<int>(std::floor(fx)), 0, tilesX - 1);
            int tx2 = std::clamp(tx1 + 1, 0, tilesX - 1);
            double wx = std::clamp(fx - tx1, 0.0, 1.0);

            int idx = y * w + x;
            uint8_t val = V[idx];

            double v11 = tileLUTs[ty1 * tilesX + tx1][val];
            double v21 = tileLUTs[ty1 * tilesX + tx2][val];
            double v12 = tileLUTs[ty2 * tilesX + tx1][val];
            double v22 = tileLUTs[ty2 * tilesX + tx2][val];

            double top = v11 * (1.0 - wx) + v21 * wx;
            double bot = v12 * (1.0 - wx) + v22 * wx;
            double newV = (top * (1.0 - wy) + bot * wy) / 255.0;

            hsvToRgb(H[idx], S[idx], newV, dPtr[idx * 3 + 0], dPtr[idx * 3 + 1], dPtr[idx * 3 + 2]);
        }
    });

    return dst;
}

ImageBuffer ImageProcessor::sharpenLaplacian(const ImageBuffer& src, PaddingMode padMode, bool use8Neighbors, double strength) {
    if (src.isEmpty()) return src;
    int w = src.width();
    int h = src.height();
    ImageBuffer dst(w, h);

    const int k4[3][3] = {
        { 0, -1,  0},
        {-1,  4, -1},
        { 0, -1,  0}
    };
    const int k8[3][3] = {
        {-1, -1, -1},
        {-1,  8, -1},
        {-1, -1, -1}
    };

    parallelForRows(h, [&](int y) {
        for (int x = 0; x < w; ++x) {
            for (int c = 0; c < 3; ++c) {
                int laplaceSum = 0;
                for (int ky = -1; ky <= 1; ++ky) {
                    for (int kx = -1; kx <= 1; ++kx) {
                        int weight = use8Neighbors ? k8[ky + 1][kx + 1] : k4[ky + 1][kx + 1];
                        if (weight != 0) {
                            laplaceSum += weight * src.getPixelPadded(x + kx, y + ky, c, padMode);
                        }
                    }
                }
                double sharpened = src.at(x, y, c) + strength * laplaceSum;
                dst.at(x, y, c) = static_cast<uint8_t>(std::clamp(std::round(sharpened), 0.0, 255.0));
            }
        }
    });

    return dst;
}

ImageBuffer ImageProcessor::gaussianBlurSeparable(const ImageBuffer& src, PaddingMode padMode, int radius, double sigma) {
    if (src.isEmpty() || radius <= 0) return src;
    int w = src.width();
    int h = src.height();

    int kSize = 2 * radius + 1;
    std::vector<double> kernel(kSize);
    double sum = 0.0;
    double twoSigmaSq = 2.0 * sigma * sigma;

    for (int i = -radius; i <= radius; ++i) {
        double val = std::exp(-(i * i) / twoSigmaSq);
        kernel[i + radius] = val;
        sum += val;
    }
    for (double& v : kernel) v /= sum;

    ImageBuffer temp(w, h);
    ImageBuffer dst(w, h);

    parallelForRows(h, [&](int y) {
        for (int x = 0; x < w; ++x) {
            for (int c = 0; c < 3; ++c) {
                double acc = 0.0;
                for (int k = -radius; k <= radius; ++k) {
                    acc += src.getPixelPadded(x + k, y, c, padMode) * kernel[k + radius];
                }
                temp.at(x, y, c) = static_cast<uint8_t>(std::clamp(std::round(acc), 0.0, 255.0));
            }
        }
    });

    parallelForRows(h, [&](int y) {
        for (int x = 0; x < w; ++x) {
            for (int c = 0; c < 3; ++c) {
                double acc = 0.0;
                for (int k = -radius; k <= radius; ++k) {
                    acc += temp.getPixelPadded(x, y + k, c, padMode) * kernel[k + radius];
                }
                dst.at(x, y, c) = static_cast<uint8_t>(std::clamp(std::round(acc), 0.0, 255.0));
            }
        }
    });

    return dst;
}

ImageBuffer ImageProcessor::unsharpMasking(const ImageBuffer& src, PaddingMode padMode, int radius, double sigma, double amount) {
    if (src.isEmpty()) return src;
    int w = src.width();
    int h = src.height();

    ImageBuffer blurred = gaussianBlurSeparable(src, padMode, radius, sigma);
    ImageBuffer dst(w, h);

    const uint8_t* sPtr = src.data();
    const uint8_t* bPtr = blurred.data();
    uint8_t* dPtr = dst.data();

    parallelForRows(h, [&](int y) {
        for (int x = 0; x < w; ++x) {
            int idx = (y * w + x) * 3;
            for (int c = 0; c < 3; ++c) {
                double orig = sPtr[idx + c];
                double blur = bPtr[idx + c];
                double highFreqDetail = orig - blur;
                double res = orig + amount * highFreqDetail;
                dPtr[idx + c] = static_cast<uint8_t>(std::clamp(std::round(res), 0.0, 255.0));
            }
        }
    });

    return dst;
}