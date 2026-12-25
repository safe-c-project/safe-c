// project: TigerVNC
// ref: https://github.com/CendioOssman/tigervnc/commit/996356b6c65ca165ee1ea46a571c32a1dc3c3821
// fix: CVE-2019-15692: limit the size of the framebuffer
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <vector>

struct PixelBuffer {
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  std::vector<std::uint8_t> data;

  void set_size(std::uint32_t w, std::uint32_t h) {
    if (w > 16384 || h > 16384) throw std::runtime_error("Invalid PixelBuffer size");
    width = w;
    height = h;
    const std::uint32_t bytes = w * h * 4;
    data.resize(bytes);
  }

  void copy_rect(std::uint32_t y_to, std::uint32_t y_from) {
    if (y_to >= height || y_from >= height) return;
    const std::size_t to = std::size_t{y_to} * width * 4;
    const std::size_t from = std::size_t{y_from} * width * 4;
    for (std::size_t i = 0; i < std::size_t{width} * 4; i++) {
      const std::uint8_t v = data[from + i];
      data[to + i] = v;
    }
  }
};

int main() {
  PixelBuffer screen;
  try {
    screen.set_size(32, 32);
    screen.copy_rect(1, 0);
    screen.set_size(65535, 16385); // needs 4 GB and wraps to 196604 bytes
    screen.copy_rect(1, 0);
    std::printf("%zu\n", screen.data.size());
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}
