// project: LibRaw
// ref: https://github.com/LibRaw/LibRaw/commit/0df5490b985c419de008d32168650bff17128914
// cause: CVE-2018-5801: the image is allocated from the raw size, and a loader writes the larger visible size
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <vector>

using Pixel = std::array<std::uint16_t, 4>;

struct Sizes {
  std::size_t width = 0;
  std::size_t height = 0;
  std::size_t raw_width = 0;
  std::size_t raw_height = 0;
};

struct LibRaw {
  Sizes sizes;
  std::vector<Pixel> image;

  void nikon_yuv_load_raw() {
    for (std::size_t row = 0; row < sizes.height; row++)
      for (std::size_t col = 0; col < sizes.width; col++) image[row * sizes.width + col][0] = static_cast<std::uint16_t>(row ^ col);
  }

  void unpack() {
    image.resize(sizes.raw_width * sizes.raw_height);
    nikon_yuv_load_raw();
  }
};

int main() {
  LibRaw raw;
  raw.sizes.width = 40;
  raw.sizes.height = 30;
  raw.sizes.raw_height = 30; // the raw width is missing from the file
  raw.unpack();
  std::printf("%zu\n", raw.image.size());
}
