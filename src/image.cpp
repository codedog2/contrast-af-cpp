// image.cpp
// stb_image is a single-header public-domain library; we instantiate it here.

#include "image.hpp"

// stb_image declares many helpers we don't use; silence the resulting
// -Wunused-function noise just for this translation unit.
#if defined(__GNUC__)
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Wunused-function"
#endif

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#include "../third_party/stb_image.h"

#if defined(__GNUC__)
#  pragma GCC diagnostic pop
#endif

namespace af {

Image load_image(const std::string& path) {
    Image img;
    int w = 0, h = 0, c = 0;
    unsigned char* pixels = stbi_load(path.c_str(), &w, &h, &c, 0);
    if (!pixels) return img;

    img.width = w;
    img.height = h;
    img.channels = c;
    img.path = path;
    img.data.assign(pixels, pixels + static_cast<size_t>(w) * h * c);
    stbi_image_free(pixels);
    return img;
}

}  // namespace af
