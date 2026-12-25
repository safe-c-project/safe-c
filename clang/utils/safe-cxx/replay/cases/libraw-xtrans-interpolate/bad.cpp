// project: LibRaw
// ref: https://github.com/LibRaw/LibRaw/commit/5563e6ddc3f7cb93d98b491194ceebdee7288d36
// cause: CVE-2017-16910: an image smaller than one tile makes the unsigned loop limits wrap and the interpolation reads outside the image
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <vector>

constexpr std::size_t kTile = 32;

struct RawImage {
  std::size_t width = 0;
  std::size_t height = 0;
  std::vector<std::uint16_t> pixels;
};

unsigned long xtrans_interpolate(const RawImage &image) {
  unsigned long green = 0;
  const std::size_t last_row = image.height - 19;
  const std::size_t last_col = image.width - 19;
  for (std::size_t top = 3; top < last_row; top += kTile - 16)
    for (std::size_t left = 3; left < last_col; left += kTile - 16)
      for (std::size_t col = left; col < std::min(left + kTile, image.width - 3); col++)
        green += image.pixels[top * image.width + col + 3];
  return green;
}

int main() {
  RawImage image;
  image.width = 64;
  image.height = 16;
  image.pixels.resize(1024, 3);
  try {
    std::printf("%lu\n", xtrans_interpolate(image));
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}
