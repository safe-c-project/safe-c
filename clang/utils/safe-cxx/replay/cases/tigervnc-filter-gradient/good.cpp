// project: TigerVNC
// ref: https://github.com/CendioOssman/tigervnc/commit/b4ada8d0c6dac98c8b91fc64d112569a8ae5fb95
// fix: CVE-2019-15693: handle the first pixel inside the loop
#include <array>
#include <cstdint>
#include <cstdio>
#include <vector>

struct Rect {
  std::size_t width = 0;
  std::size_t height = 0;
};

std::vector<std::uint8_t> filter_gradient(const std::vector<std::uint8_t> &in, const Rect &r) {
  std::vector<std::uint8_t> out(r.width * r.height * 3);
  std::vector<std::uint8_t> previous(r.width * 3 + 3);
  for (std::size_t y = 0; y < r.height; y++) {
    std::array<std::uint8_t, 3> pixel = {};
    for (std::size_t x = 0; x < r.width; x++)
      for (std::size_t c = 0; c < 3; c++) {
        pixel[c] = static_cast<std::uint8_t>(in[(y * r.width + x) * 3 + c] + pixel[c] + previous[x * 3 + c]);
        out[(y * r.width + x) * 3 + c] = pixel[c];
      }
    for (std::size_t i = 0; i < r.width * 3; i++) previous[i] = out[y * r.width * 3 + i];
  }
  return out;
}

int main() {
  Rect r;
  r.height = 4; // the server sends a rectangle with no width
  std::vector<std::uint8_t> in;
  std::printf("%zu\n", filter_gradient(in, r).size());
}
