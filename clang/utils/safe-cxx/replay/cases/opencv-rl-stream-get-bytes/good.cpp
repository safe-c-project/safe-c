// project: OpenCV
// ref: https://github.com/opencv/opencv/pull/9376
// fix: CVE-2017-12603: check the rounded count against the row
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <vector>

class ByteStream {
public:
  explicit ByteStream(std::vector<std::uint8_t> bytes) : block(std::move(bytes)) {}
  std::uint8_t get_byte() { return pos < block.size() ? block[pos++] : 0; }
  void get_bytes(std::vector<std::uint8_t> &out, std::size_t count) {
    for (std::size_t i = 0; i < count; i++) out[i] = get_byte();
  }

private:
  std::vector<std::uint8_t> block;
  std::size_t pos = 0;
};

unsigned read_absolute_run(ByteStream &stream, std::size_t width) {
  std::vector<std::uint8_t> source(width + 4);
  const std::size_t code = stream.get_byte();
  const std::size_t size = (code + 1) & ~std::size_t{1};
  if (size >= source.size()) throw std::runtime_error("run is longer than the row");
  stream.get_bytes(source, size);
  unsigned sum = 0;
  for (std::size_t x = 0; x < std::min(code, width); x++) sum += source[x];
  return sum;
}

int main() {
  std::vector<std::uint8_t> file(300, 1);
  file[0] = 40;
  ByteStream stream(file);
  try {
    std::printf("%u\n", read_absolute_run(stream, 16));
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}
