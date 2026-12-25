// project: Exiv2
// ref: https://github.com/Exiv2/exiv2/pull/430
// fix: CVE-2018-19535: compare the position with the end of the text
#include <cstdint>
#include <cstdio>
#include <vector>

std::vector<std::uint8_t> read_raw_profile(const std::vector<char> &text) {
  std::vector<std::uint8_t> info;
  if (text.size() <= 1) return info;
  std::size_t sp = 1;
  while (sp < text.size() && text[sp] != '\n') sp++;
  if (sp == text.size()) return info;
  sp++;
  std::size_t length = 0;
  while (sp < text.size() && text[sp] >= '0' && text[sp] <= '9') {
    length = length * 10 + static_cast<std::size_t>(text[sp] - '0');
    sp++;
  }
  for (; sp < text.size() && info.size() < length; sp++) info.push_back(static_cast<std::uint8_t>(text[sp]));
  return info;
}

int main() {
  std::vector<char> good = {'\n', 'e', 'x', 'i', 'f', '\n', '2', ' ', 'a', 'b'};
  std::printf("%zu\n", read_raw_profile(good).size());
  // A text chunk that holds no newline at all.
  std::vector<char> crafted(33, 'e');
  std::printf("%zu\n", crafted.size());
  std::printf("%zu\n", read_raw_profile(crafted).size());
}
