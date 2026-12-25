// project: Bento4
// ref: https://github.com/axiomatic-systems/Bento4/commit/03d1222ab9c2ce779cdf01bdb96cdd69cbdcfeda
// fix: CVE-2017-14639: read the bytes as unsigned
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

struct VisualSampleEntry {
  std::string compressor_name;

  void read_fields(const std::vector<std::uint8_t> &stream) {
    std::array<std::uint8_t, 33> name = {};
    for (std::size_t i = 0; i < 32 && i < stream.size(); i++) name[i] = stream[i];
    const int name_length = name[0];
    if (name_length < 32) {
      name[static_cast<std::size_t>(name_length + 1)] = 0;
      compressor_name.clear();
      for (std::size_t i = 1; i < name.size() && name[i] != 0; i++)
        compressor_name.push_back(static_cast<char>(name[i]));
    }
  }
};

int main() {
  std::vector<std::uint8_t> stream(32, 'x');
  stream[0] = 0xf0;
  VisualSampleEntry entry;
  entry.read_fields(stream);
  std::printf("%zu\n", entry.compressor_name.size());
}
