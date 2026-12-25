// project: HHVM
// ref: https://github.com/facebook/hhvm/commit/f9680d21beaa9eb39d166e8810e29fbafa51ad15
// cause: CVE-2019-11926: a frame header marker shorter than its fixed fields is read as if it were complete
#include <cstdint>
#include <cstdio>
#include <vector>

struct SofInfo {
  unsigned bits = 0;
  unsigned width = 0;
  unsigned height = 0;
  unsigned components = 0;
};

using Section = std::vector<std::uint8_t>;

unsigned get16(const Section &s, std::size_t at) { return static_cast<unsigned>(s[at]) << 8 | s[at + 1]; }

SofInfo process_sof(const Section &data) {
  SofInfo info;
  info.bits = data[2];
  info.height = get16(data, 3);
  info.width = get16(data, 5);
  info.components = data[7];
  return info;
}

SofInfo scan_header(const std::vector<Section> &sections) {
  SofInfo info;
  for (const Section &section : sections) {
    info = process_sof(section);
  }
  return info;
}

int main() {
  std::vector<Section> sections;
  sections.push_back(Section{0, 11, 8, 0, 64, 0, 48, 3, 1, 1, 0});
  std::printf("%u\n", scan_header(sections).width);
  sections.push_back(Section{0, 4, 8, 0});
  std::printf("%u\n", scan_header(sections).width);
}
