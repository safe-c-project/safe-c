// project: Quassel IRC
// ref: https://github.com/quassel/quassel/commit/8b5ecd226f9208af3074b33d3b7cf5e14f55b138
// fix: CVE-2014-8483: refuse a message that is not whole blocks
#include <cstdio>
#include <string>

int value_of(char c) {
  if (c >= 'a' && c <= 'z') return c - 'a';
  if (c >= 'A' && c <= 'Z') return c - 'A' + 26;
  return c == '/' ? 62 : 0;
}

std::string b64_to_byte(const std::string &encoded) {
  std::string decoded;
  std::size_t k = 0;
  while (k < encoded.size()) {
    unsigned right = 0, left = 0;
    for (int i = 0; i < 6; i++) right |= static_cast<unsigned>(value_of(encoded[k++])) << (i * 5);
    for (int i = 0; i < 6; i++) left |= static_cast<unsigned>(value_of(encoded[k++])) << (i * 5);
    decoded.push_back(static_cast<char>(left & 0x7f));
    decoded.push_back(static_cast<char>(right & 0x7f));
  }
  return decoded;
}

std::string blowfish_ecb(const std::string &cipher_text) {
  if (cipher_text.size() % 12 != 0) return cipher_text;
  return b64_to_byte(cipher_text);
}

int main() {
  std::string message(25, 'q');
  std::printf("%zu\n", blowfish_ecb(message).size());
}
