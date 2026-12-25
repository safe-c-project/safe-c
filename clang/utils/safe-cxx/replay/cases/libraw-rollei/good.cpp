// project: LibRaw
// ref: https://github.com/LibRaw/LibRaw/commit/fd6330292501983ac75fe4162275794b18445bd9
// fix: CVE-2018-5810: skip the positions outside the image
#include <array>
#include <cstdint>
#include <cstdio>
#include <vector>

struct RolleiDecoder {
  std::size_t raw_width = 0;
  std::size_t raw_height = 0;
  std::vector<std::uint16_t> raw_image;
  int errors = 0;

  void load_raw(const std::vector<std::uint8_t> &file) {
    raw_image.resize(raw_width * raw_height);
    std::size_t iten = 0;
    std::size_t isix = raw_width * raw_height * 5 / 8;
    for (std::size_t at = 0; at + 10 <= file.size(); at += 10) {
      std::array<std::size_t, 16> todo = {};
      for (std::size_t i = 0; i < 10; i += 2) {
        todo[i] = iten++;
        todo[i + 1] = static_cast<std::size_t>(file[at + i]) << 8 | file[at + i + 1];
      }
      for (std::size_t i = 10; i < 16; i += 2) {
        todo[i] = isix++;
        todo[i + 1] = file[at + i - 8];
      }
      for (std::size_t i = 0; i < 16; i += 2)
        if (todo[i] < raw_image.size())
          raw_image[todo[i]] = static_cast<std::uint16_t>(todo[i + 1] & 0x3ff);
        else
          errors++;
    }
  }
};

int main() {
  RolleiDecoder decoder;
  decoder.raw_width = 16;
  decoder.raw_height = 4;
  decoder.load_raw(std::vector<std::uint8_t>(400, 77)); // more data than the image has pixels
  std::printf("%d\n", decoder.errors);
}
