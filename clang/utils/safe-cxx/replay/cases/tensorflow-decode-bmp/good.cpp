// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/commit/49f73c55d56edffebde4bca4a407ad69c1cae433
// fix: CVE-2018-21233: limit the dimensions and compare in 64 bits
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

struct BmpHeader {
  std::uint32_t header_size = 54;
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  std::uint32_t channels = 3;
};

unsigned long decode_bmp(const std::vector<std::uint8_t> &input, const BmpHeader &header) {
  const std::uint64_t row_size = (std::uint64_t{header.channels} * header.width + 3) / 4 * 4;
  if (std::uint64_t{header.width} * header.height >= (1u << 28)) return 0;
  const std::uint64_t needed = header.header_size + row_size * header.height;
  if (needed > input.size()) return 0;
  unsigned long sum = 0;
  for (std::uint32_t y = 0; y < header.height; y++)
    for (std::uint32_t x = 0; x < header.width * header.channels; x++)
      sum += input[header.header_size + std::size_t{y} * row_size + x];
  return sum;
}

int main() {
  std::vector<std::uint8_t> input(4096, 1);
  BmpHeader header;
  header.width = 1024;
  header.height = 0x55555556; // times the row size of 3072 is 2048 in 32 bits
  header.header_size = 0;
  std::printf("%lu\n", decode_bmp(input, header));
}
