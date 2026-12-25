// project: LibRaw
// ref: https://github.com/LibRaw/LibRaw/commit/fd6330292501983ac75fe4162275794b18445bd9
// cause: CVE-2018-5808: two rows are read into a 2064 element array and the width comes from the file
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

struct BitReader {
  std::vector<std::uint8_t> bytes;
  std::size_t pos = 0;
  std::uint8_t next() { return bytes[pos++ % bytes.size()]; }
};

double find_green(BitReader &reader, std::size_t width) {
  std::array<std::array<std::uint16_t, 2064>, 2> img = {};
  std::array<double, 2> sum = {0, 0};
  for (std::size_t c = 0; c < 2; c++)
    for (std::size_t col = 0; col < width; col++) img[c][col] = static_cast<std::uint16_t>(reader.next() << 4);
  for (std::size_t c = 0; c + 1 < width; c++) {
    sum[c & 1] += std::abs(img[0][c] - img[1][c + 1]);
    sum[~c & 1] += std::abs(img[1][c] - img[0][c + 1]);
  }
  return sum[1] > 0 ? 100 * sum[0] / sum[1] : 0;
}

int main() {
  BitReader reader;
  reader.bytes = std::vector<std::uint8_t>{1, 9, 4, 200, 7};
  std::printf("%.1f\n", find_green(reader, 640));
  std::printf("%.1f\n", find_green(reader, 6000));
}
