// sharpness.cpp
// See sharpness.hpp for algorithm descriptions and references.

#include "sharpness.hpp"

#include <algorithm>
#include <cmath>

namespace af {

std::vector<float> rgb_to_grayscale(const unsigned char* data,
                                    int width, int height, int channels) {
    std::vector<float> gray(static_cast<size_t>(width) * height);
    const size_t n = gray.size();
    if (channels >= 3) {
        for (size_t i = 0; i < n; ++i) {
            const unsigned char* px = data + i * channels;
            gray[i] = 0.299f * px[0] + 0.587f * px[1] + 0.114f * px[2];
        }
    } else {
        for (size_t i = 0; i < n; ++i) {
            gray[i] = static_cast<float>(data[i * channels]);
        }
    }
    return gray;
}

double variance_of_laplacian(const std::vector<float>& gray, int W, int H) {
    if (W < 3 || H < 3) return 0.0;

    const size_t n = static_cast<size_t>(W - 2) * (H - 2);
    std::vector<float> lap;
    lap.reserve(n);

    for (int y = 1; y < H - 1; ++y) {
        const float* row_prev = &gray[(y - 1) * W];
        const float* row_curr = &gray[y * W];
        const float* row_next = &gray[(y + 1) * W];
        for (int x = 1; x < W - 1; ++x) {
            float v = row_prev[x] + row_next[x]
                    + row_curr[x - 1] + row_curr[x + 1]
                    - 4.0f * row_curr[x];
            lap.push_back(v);
        }
    }

    double mean = 0.0;
    for (float v : lap) mean += v;
    mean /= static_cast<double>(lap.size());

    double var = 0.0;
    for (float v : lap) {
        double d = v - mean;
        var += d * d;
    }
    return var / static_cast<double>(lap.size());
}

double tenengrad(const std::vector<float>& gray, int W, int H) {
    if (W < 3 || H < 3) return 0.0;

    double sum = 0.0;
    for (int y = 1; y < H - 1; ++y) {
        const float* row_prev = &gray[(y - 1) * W];
        const float* row_curr = &gray[y * W];
        const float* row_next = &gray[(y + 1) * W];
        for (int x = 1; x < W - 1; ++x) {
            // Sobel x: [-1 0 +1; -2 0 +2; -1 0 +1]
            float gx = -row_prev[x - 1] + row_prev[x + 1]
                       - 2.0f * row_curr[x - 1] + 2.0f * row_curr[x + 1]
                       - row_next[x - 1] + row_next[x + 1];
            // Sobel y: [-1 -2 -1; 0 0 0; +1 +2 +1]
            float gy = -row_prev[x - 1] - 2.0f * row_prev[x] - row_prev[x + 1]
                       + row_next[x - 1] + 2.0f * row_next[x] + row_next[x + 1];
            sum += static_cast<double>(gx) * gx + static_cast<double>(gy) * gy;
        }
    }
    return sum / static_cast<double>((W - 2) * (H - 2));
}

double modified_laplacian(const std::vector<float>& gray, int W, int H,
                          int step, float threshold) {
    if (W < 2 * step + 1 || H < 2 * step + 1) return 0.0;

    double sum = 0.0;
    long count = 0;
    for (int y = step; y < H - step; ++y) {
        for (int x = step; x < W - step; ++x) {
            float ml_x = std::fabs(2.0f * gray[y * W + x]
                                   - gray[y * W + x - step]
                                   - gray[y * W + x + step]);
            float ml_y = std::fabs(2.0f * gray[y * W + x]
                                   - gray[(y - step) * W + x]
                                   - gray[(y + step) * W + x]);
            float ml = ml_x + ml_y;
            if (ml >= threshold) sum += ml;
            ++count;
        }
    }
    return count > 0 ? sum / static_cast<double>(count) : 0.0;
}

// Variance of 4-neighbour Laplacian restricted to a sub-rectangle.
static double vol_subregion(const std::vector<float>& gray, int W, int H,
                            int x0, int y0, int x1, int y1) {
    int xs = std::max(x0, 1);
    int ys = std::max(y0, 1);
    int xe = std::min(x1, W - 1);
    int ye = std::min(y1, H - 1);
    if (xe <= xs || ye <= ys) return 0.0;

    std::vector<float> lap;
    lap.reserve(static_cast<size_t>(xe - xs) * (ye - ys));

    for (int y = ys; y < ye; ++y) {
        for (int x = xs; x < xe; ++x) {
            float v = gray[(y - 1) * W + x] + gray[(y + 1) * W + x]
                    + gray[y * W + x - 1] + gray[y * W + x + 1]
                    - 4.0f * gray[y * W + x];
            lap.push_back(v);
        }
    }
    if (lap.empty()) return 0.0;

    double mean = 0.0;
    for (float v : lap) mean += v;
    mean /= static_cast<double>(lap.size());

    double var = 0.0;
    for (float v : lap) {
        double d = v - mean;
        var += d * d;
    }
    return var / static_cast<double>(lap.size());
}

std::vector<double> region_sharpness_map_3x3(const std::vector<float>& gray,
                                             int W, int H) {
    std::vector<double> regions(9, 0.0);
    int rh = H / 3;
    int rw = W / 3;
    for (int ry = 0; ry < 3; ++ry) {
        for (int rx = 0; rx < 3; ++rx) {
            int x0 = rx * rw;
            int y0 = ry * rh;
            int x1 = (rx == 2) ? W : (rx + 1) * rw;
            int y1 = (ry == 2) ? H : (ry + 1) * rh;
            regions[ry * 3 + rx] = vol_subregion(gray, W, H, x0, y0, x1, y1);
        }
    }
    return regions;
}

}  // namespace af
