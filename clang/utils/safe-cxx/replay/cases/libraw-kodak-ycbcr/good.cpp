// project: LibRaw
// ref: https://github.com/LibRaw/LibRaw/commit/8682ad204392b914ab1cc6ebcca9c27c19c1a4b4
// fix: CVE-2018-5800: throw when there is no image
#include <array>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <vector>

using Pixel = std::array<std::uint16_t, 4>;

struct LibRaw {
  std::size_t width = 0;
  std::size_t height = 0;
  bool allocate_image = true;
  std::vector<Pixel> image;

  void kodak_ycbcr_load_raw() {
    if (image.empty()) throw std::runtime_error("corrupt file");
    std::array<int, 3> rgb = {0, 0, 0};
    for (std::size_t row = 0; row < height; row++)
      for (std::size_t col = 0; col < width; col++) {
        for (std::size_t c = 0; c < 3; c++) rgb[c] += static_cast<int>(row + col + c);
        Pixel &pixel = image[row * width + col];
        for (std::size_t c = 0; c < 3; c++) pixel[c] = static_cast<std::uint16_t>(rgb[c]);
      }
  }

  void unpack() {
    if (allocate_image) image.resize(width * height);
    kodak_ycbcr_load_raw();
  }
};

int main() {
  LibRaw raw;
  raw.width = 8;
  raw.height = 8;
  raw.allocate_image = false; // the file selects a loader that does not match its flags
  try {
    raw.unpack();
    std::printf("%zu\n", raw.image.size());
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}
