// image.hpp
// Thin wrapper over stb_image to load an 8-bit RGB(A) image into memory.

#pragma once

#include <string>
#include <vector>

namespace af {

struct Image {
    int width = 0;
    int height = 0;
    int channels = 0;
    std::vector<unsigned char> data;
    std::string path;

    bool empty() const { return data.empty(); }
};

// Load an image from disk. Returns an Image with `data` empty on failure.
// Supported formats: JPEG, PNG, BMP, TGA, GIF (via stb_image).
Image load_image(const std::string& path);

}  // namespace af
