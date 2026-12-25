// project: LibRaw
// ref: https://github.com/LibRaw/LibRaw/commit/fd6330292501983ac75fe4162275794b18445bd9
// cause: CVE-2018-5811: the row size is computed from the bit depth, which rounds to less than one byte a sample for odd depths
#include <cstdint>
#include <cstdio>
#include <vector>

struct CoolscanDecoder {
  std::size_t width = 0;
  std::size_t bits_per_sample = 8;

  std::vector<unsigned> load_row(const std::vector<std::uint8_t> &file) const {
    const std::size_t row_size = width * 3 * bits_per_sample / 8;
    std::vector<std::uint8_t> row(row_size);
    for (std::size_t i = 0; i < row.size() && i < file.size(); i++) row[i] = file[i];
    std::vector<unsigned> image;
    for (std::size_t i = 0; i < width * 3; i++) {
      if (bits_per_sample <= 8)
        image.push_back(row[i]);
      else
        image.push_back(static_cast<unsigned>(row[i * 2]) << 8 | row[i * 2 + 1]);
    }
    return image;
  }
};

int main() {
  CoolscanDecoder decoder;
  decoder.width = 100;
  decoder.bits_per_sample = 4;
  std::vector<std::uint8_t> file(600, 9);
  std::printf("%zu\n", decoder.load_row(file).size());
}
