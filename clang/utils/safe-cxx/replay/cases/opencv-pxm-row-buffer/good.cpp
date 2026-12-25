// project: OpenCV
// ref: https://github.com/opencv/opencv/pull/9376
// fix: CVE-2017-12862: size the row for the widest sample
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <vector>

struct PxmHeader {
  std::size_t width = 0;
  std::size_t channels = 3;
  int max_value = 255;
};

int read_number(int &state) {
  state = (state * 31 + 7) % 65521;
  return state;
}

unsigned long read_ascii_row(const PxmHeader &header, int seed) {
  const std::size_t samples = header.width * header.channels;
  std::vector<std::uint8_t> source(samples * 2);
  int state = seed;
  for (std::size_t x = 0; x < samples; x++) {
    const int code = std::min(read_number(state), header.max_value);
    if (header.max_value > 255) {
      source[x * 2] = static_cast<std::uint8_t>(code >> 8);
      source[x * 2 + 1] = static_cast<std::uint8_t>(code & 0xff);
    } else {
      source[x] = static_cast<std::uint8_t>(code);
    }
  }
  unsigned long sum = 0;
  for (std::uint8_t b : source) sum += b;
  return sum;
}

int main() {
  PxmHeader header;
  header.width = 40;
  header.max_value = 65535;
  std::printf("%lu\n", read_ascii_row(header, 5));
}
