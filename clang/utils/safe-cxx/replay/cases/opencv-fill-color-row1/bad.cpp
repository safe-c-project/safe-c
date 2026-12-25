// project: OpenCV
// ref: https://github.com/opencv/opencv/pull/9376
// cause: CVE-2017-12597: the row offset is computed in 32 bits from a header size nobody limits, so a one bit row is filled outside the image
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <vector>

struct Image {
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  std::vector<std::uint8_t> data;
};

void fill_color_row1(Image &image, std::size_t begin, const std::vector<std::uint8_t> &bits) {
  for (std::uint32_t x = 0; x < image.width; x++) {
    const bool on = (bits[x / 8] >> (7 - x % 8)) & 1;
    image.data[begin + x] = on ? 255 : 0;
  }
}

Image read_bmp(std::uint32_t width, std::uint32_t height) {
  Image image;
  image.width = width;
  image.height = height;
  const std::uint32_t bytes = width * height; // wraps for a crafted header
  image.data.resize(bytes);
  std::vector<std::uint8_t> bits(width / 8 + 1, 0xaa);
  for (std::uint32_t y = 0; y < std::min(height, 4u); y++) fill_color_row1(image, y * width, bits);
  return image;
}

int main() {
  try {
    std::printf("%zu\n", read_bmp(64, 4).data.size());
    std::printf("%zu\n", read_bmp(4096, (1u << 20) + 1).data.size());
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}
