// project: LibRaw
// ref: https://github.com/LibRaw/LibRaw/commit/9f26ce37f5be86ea11bfc6831366558650b1f6ff
// fix: CVE-2018-5806: throw when there is no image
#include <array>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <vector>

struct FourColorImage {
  std::vector<std::array<std::uint16_t, 4>> pixels;
};

struct LeafDecoder {
  unsigned filters = 0;
  std::size_t raw_width = 16;
  std::vector<std::uint16_t> raw_image;
  std::unique_ptr<FourColorImage> _Nullable image;

  void leaf_hdr_load_raw(std::size_t channel) {
    std::vector<std::uint16_t> pixel(raw_width, 700);
    if (filters != 0) {
      raw_image = pixel;
      return;
    }
    if (!image) throw std::runtime_error("corrupt file");
    for (std::size_t col = 0; col < raw_width; col++) image->pixels.at(col)[channel] = pixel[col];
  }
};

int main() {
  LeafDecoder decoder;
  try {
    decoder.leaf_hdr_load_raw(1);
    std::printf("%zu\n", decoder.raw_image.size());
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}
