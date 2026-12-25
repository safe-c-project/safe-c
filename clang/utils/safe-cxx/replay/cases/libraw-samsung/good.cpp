// project: LibRaw
// ref: https://github.com/LibRaw/LibRaw/commit/fd6330292501983ac75fe4162275794b18445bd9
// fix: CVE-2018-5807: check the source and destination index
#include <array>
#include <cstdint>
#include <cstdio>
#include <vector>

struct SamsungDecoder {
  std::size_t raw_width = 32;
  std::size_t raw_height = 4;
  std::vector<std::uint16_t> raw;
  int errors = 0;

  void load_block(std::size_t row, std::size_t col, bool from_above) {
    for (std::size_t c = 0; c < 16; c++) {
      const std::size_t dest = row * raw_width + col + c;
      const std::size_t src = from_above ? dest - 2 * raw_width : dest - 2;
      if (dest >= raw.size() || src >= raw.size()) {
        errors++;
        continue;
      }
      raw[dest] = static_cast<std::uint16_t>(raw[src] + c);
    }
  }

  void load_raw(const std::vector<bool> &directions) {
    raw.resize(raw_width * raw_height, 128);
    std::size_t block = 0;
    for (bool from_above : directions) {
      load_block(block / 2, block % 2 * 16 + (block == 0 ? 2 : 0), from_above);
      block++;
    }
  }
};

int main() {
  SamsungDecoder decoder;
  decoder.load_raw(std::vector<bool>{true, false});
  std::printf("%d\n", decoder.errors);
}
