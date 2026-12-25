// project: LibSass
// ref: https://github.com/sass/libsass/pull/2767
// cause: CVE-2018-19839: a sequence cut off at the end of the source is replaced one byte at a time by a reader that steps over the end
#include <cstdio>
#include <string>
#include <vector>

std::size_t sequence_length(unsigned char lead) {
  if (lead < 0x80) return 1;
  if ((lead >> 5) == 6) return 2;
  if ((lead >> 4) == 14) return 3;
  return 4;
}

std::string replace_invalid(const std::vector<char> &source) {
  std::string out;
  std::size_t start = 0;
  while (start < source.size()) {
    const std::size_t length = sequence_length(static_cast<unsigned char>(source[start]));
    for (std::size_t i = 0; i < length; i++) out.push_back(source[start + i]);
    start += length;
  }
  return out;
}

int main() {
  std::vector<char> valid = {'b', static_cast<char>(0xc3), static_cast<char>(0xa9)};
  std::printf("%zu\n", replace_invalid(valid).size());
  std::vector<char> line = {'a', ':', ' ', static_cast<char>(0xf0), static_cast<char>(0x9f)};
  std::printf("%zu\n", replace_invalid(line).size());
}
