// project: MediaInfoLib
// ref: https://github.com/MediaArea/MediaInfoLib/pull/1111
// cause: CVE-2019-11373: the alignment byte is subtracted from an empty element, so its size wraps and a number is read from it
#include <cstdint>
#include <cstdio>
#include <vector>

struct Element {
  std::size_t begin = 0;
  std::size_t size = 0;
  std::size_t alignment_byte = 0;
};

struct Analyzer {
  std::vector<std::uint8_t> buffer;

  std::uint64_t get_l8(const Element &e) const {
    if (e.size < 8) return 0; // not enough data
    std::uint64_t value = 0;
    for (std::size_t i = 0; i < 8; i++) value |= std::uint64_t{buffer[e.begin + i]} << (8 * i);
    return value;
  }

  std::uint64_t data_parse(Element e) const {
    e.size -= e.alignment_byte;
    return get_l8(e);
  }
};

int main() {
  Analyzer analyzer;
  analyzer.buffer.resize(24, 1);
  Element full;
  full.begin = 8;
  full.size = 9;
  full.alignment_byte = 1;
  Element empty;
  empty.begin = 24;
  empty.alignment_byte = 1;
  const bool same = analyzer.data_parse(full) == analyzer.data_parse(empty);
  std::printf("%d\n", same);
}
