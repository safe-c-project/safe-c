// project: LibRaw
// ref: https://github.com/LibRaw/LibRaw/commit/fd6330292501983ac75fe4162275794b18445bd9
// cause: CVE-2018-5812: the loader writes through the image pointer of a file for which no image was allocated
#include <array>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <vector>

struct FourColorImage {
  std::vector<std::array<std::uint16_t, 4>> pixels;
};

struct CoolscanDecoder {
  std::size_t width = 4;
  std::vector<std::uint16_t> curve = std::vector<std::uint16_t>(256, 12);
  std::unique_ptr<FourColorImage> _Nullable image;

  void nikon_coolscan_load_raw(const std::vector<std::uint8_t> &row) {
    for (std::size_t col = 0; col < width; col++) {
      std::array<std::uint16_t, 4> &pixel = image->pixels.at(col);
      for (std::size_t c = 0; c < 3; c++) pixel[c] = curve[row.at(col * 3 + c)];
    }
  }
};

int main() {
  CoolscanDecoder decoder;
  std::vector<std::uint8_t> row(12, 80);
  try {
    decoder.nikon_coolscan_load_raw(row);
    std::printf("%zu\n", decoder.width);
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}
