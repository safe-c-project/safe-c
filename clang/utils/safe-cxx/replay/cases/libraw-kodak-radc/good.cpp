// project: LibRaw
// ref: https://github.com/LibRaw/LibRaw/commit/8682ad204392b914ab1cc6ebcca9c27c19c1a4b4
// fix: CVE-2018-5802: throw when the width is larger
#include <array>
#include <cstdio>
#include <stdexcept>
#include <vector>

struct RadcDecoder {
  std::size_t width = 0;
  std::size_t raw_width = 0;
  std::vector<int> raw;

  void load_raw(std::size_t rows) {
    if (width > 768 || raw_width > 768) throw std::runtime_error("corrupt file");
    std::array<std::array<short, 386>, 3> buf = {};
    for (auto &line : buf) line.fill(2048);
    for (std::size_t row = 0; row < rows; row++) {
      for (std::size_t col = 1; col <= width / 2; col++)
        buf[1][col] = static_cast<short>((buf[0][col] + buf[0][col - 1] + buf[1][col - 1]) / 3);
      for (std::size_t col = 0; col < width / 2; col++) raw.push_back(buf[1][col]);
      const std::array<short, 386> last = buf[1];
      buf[0] = last;
    }
  }
};

int main() {
  RadcDecoder decoder;
  decoder.width = 4000;
  decoder.raw_width = 4000;
  try {
    decoder.load_raw(2);
    std::printf("%zu\n", decoder.raw.size());
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}
