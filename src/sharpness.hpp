// sharpness.hpp
// Sharpness (focus) metrics for contrast-detection auto-focus.
//
// Implements three classical metrics:
//   1. Variance of the Laplacian       (Pech-Pacheco et al., 2000)
//   2. Tenengrad                        (Krotkov, 1988)
//   3. Sum-Modified Laplacian (SML)     (Nayar & Nakagawa, 1994)
//
// All metrics operate on a single-channel float grayscale buffer
// in row-major order (gray[y * width + x]).
//
// Higher values indicate a sharper image. The image with the maximum
// score across a focus bracket is selected as the in-focus frame.

#pragma once

#include <vector>

namespace af {

// Convert an interleaved 8-bit RGB(A) buffer to BT.601 luma (Y) as float.
// `channels` >= 3 uses 0.299 R + 0.587 G + 0.114 B.
// `channels` == 1 copies the byte.
std::vector<float> rgb_to_grayscale(const unsigned char* data,
                                    int width, int height, int channels);

// Variance of the 4-neighbour Laplacian.
// Kernel: [ 0  1  0;  1 -4  1;  0  1  0 ].
double variance_of_laplacian(const std::vector<float>& gray, int W, int H);

// Tenengrad: mean squared Sobel gradient magnitude.
// Sobel kernels are 3x3 separable; we compute |Gx|^2 + |Gy|^2 per pixel.
double tenengrad(const std::vector<float>& gray, int W, int H);

// Nayar & Nakagawa Sum-Modified Laplacian.
// ML(x, y) = | 2*I(x,y) - I(x-d, y) - I(x+d, y) |
//          + | 2*I(x,y) - I(x, y-d) - I(x, y+d) |
// Pixel contributes only when ML >= threshold (rejects sensor noise).
double modified_laplacian(const std::vector<float>& gray, int W, int H,
                          int step = 1, float threshold = 7.0f);

// Region-wise variance-of-Laplacian on a 3x3 grid.
// Returns 9 scores in row-major order (top-left, top, top-right, ..., bottom-right).
// Useful for simulating multi-point AF focus selection.
std::vector<double> region_sharpness_map_3x3(const std::vector<float>& gray,
                                             int W, int H);

}  // namespace af
