// project: DuckDB
// ref: https://github.com/duckdb/duckdb/commit/8172ed013a31a32aa27f54df2b9055aa78914031
// fix: pass the remaining length
#include <cstdio>
#include <span>
#include <vector>

int sequence_length(unsigned char lead) {
  if (lead < 0x80) return 1;
  if (lead < 0xE0) return 2;
  return lead < 0xF0 ? 3 : 4;
}

int count_codepoints(std::span<const unsigned char> s) {
  int count = 0;
  std::size_t i = 0;
  while (i < s.size()) {
    std::size_t n = static_cast<std::size_t>(sequence_length(s[i]));
    if (n > s.size() - i) return -1;
    unsigned codepoint = s[i];
    for (std::size_t k = 1; k < n; ++k) codepoint = (codepoint << 6) | (s[i + k] & 0x3Fu);
    if (codepoint != 0) ++count;
    i += n;
  }
  return count;
}

int main() {
  std::vector<unsigned char> text(16, 'a');
  text[15] = 0xF0;
  std::printf("%d\n", count_codepoints(text));
}
