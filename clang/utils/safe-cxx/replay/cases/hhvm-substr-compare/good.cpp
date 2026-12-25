// project: HHVM
// ref: https://github.com/facebook/hhvm/commit/08193b7f0cd3910256e00d599f0f3eb2519c44ca
// fix: CVE-2020-1919: take the minimum
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

int compare_bytes(const std::vector<char> &a, std::size_t offset, const std::vector<char> &b, std::size_t length) {
  for (std::size_t i = 0; i < length; i++) {
    const int d = a[offset + i] - b[i];
    if (d != 0) return d;
  }
  return 0;
}

int substr_compare(const std::vector<char> &main_text, const std::vector<char> &text, std::size_t offset, std::size_t length) {
  if (offset >= main_text.size()) return 0;
  const std::size_t compared = std::min(main_text.size() - offset, std::min(text.size(), length));
  return compare_bytes(main_text, offset, text, compared);
}

std::vector<char> bytes(std::size_t n, char c) {
  std::vector<char> v(n, c);
  return v;
}

int main() {
  std::vector<char> main_text = bytes(16, 'a');
  std::vector<char> text = bytes(64, 'a');
  std::printf("%d\n", substr_compare(main_text, text, 4, 1000));
}
