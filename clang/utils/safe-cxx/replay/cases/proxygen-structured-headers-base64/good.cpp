// project: Proxygen
// ref: https://github.com/facebook/proxygen/commit/2f07985bef9fbae124cc63e5c0272e32da4fdaec
// fix: CVE-2019-11921: decode with a function that refuses malformed text
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

int value_of(char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= 'a' && c <= 'z') return c - 'a' + 26;
  if (c >= '0' && c <= '9') return c - '0' + 52;
  return c == '+' ? 62 : c == '/' ? 63 : 0;
}

std::vector<std::uint8_t> decode_base64(const std::string &encoded) {
  std::vector<std::uint8_t> out;
  std::size_t padding = 0;
  for (char c : encoded) padding += c == '=';
  if (encoded.size() % 4 != 0 || padding > 2) return out;
  unsigned bits = 0, held = 0;
  for (char c : encoded) {
    bits = bits << 6 | static_cast<unsigned>(value_of(c));
    held += 6;
    if (held >= 8) {
      held -= 8;
      out.push_back(static_cast<std::uint8_t>(bits >> held));
    }
  }
  // The padding decoded to bytes that are not part of the content.
  for (std::size_t i = 0; i < padding; i++) out[out.size() - 1 - i] = 0;
  while (!out.empty() && out.back() == 0) out.pop_back();
  return out;
}

int main() {
  std::printf("%zu\n", decode_base64(std::string("aGVsbG8=")).size());
  std::printf("%zu\n", decode_base64(std::string("a=======")).size());
}
