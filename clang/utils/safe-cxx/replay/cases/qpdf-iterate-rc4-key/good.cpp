// project: QPDF
// ref: https://github.com/qpdf/qpdf/commit/dea704f0ab7f625e1e7b3f9a1110b45b63157317
// fix: CVE-2017-18184: pad the key to the length first
#include <cstdint>
#include <cstdio>
#include <span>
#include <string>
#include <vector>

struct EncryptionData {
  std::size_t length_bytes = 5;
  int revision = 3;
};

void rc4(std::span<std::uint8_t> data, const std::vector<std::uint8_t> &key) {
  std::size_t k = 0;
  for (std::uint8_t &b : data) b ^= key[k++ % key.size()];
}

void iterate_rc4(std::span<std::uint8_t> data, const std::vector<std::uint8_t> &original, std::size_t key_length, int iterations) {
  std::vector<std::uint8_t> key(key_length);
  for (int i = 0; i < iterations; i++) {
    for (std::size_t j = 0; j < key_length; j++) key[j] = static_cast<std::uint8_t>(original[j] ^ i);
    rc4(data, key);
  }
}

std::vector<std::uint8_t> compute_u_value(const std::vector<std::uint8_t> &file_key, const EncryptionData &data) {
  std::vector<std::uint8_t> digest(16, 0x55);
  std::vector<std::uint8_t> key = file_key;
  if (key.size() < data.length_bytes) key.resize(data.length_bytes);
  iterate_rc4(digest, key, data.length_bytes, data.revision >= 3 ? 20 : 1);
  return digest;
}

int main() {
  EncryptionData data;
  data.length_bytes = 40;
  std::vector<std::uint8_t> file_key(16, 0x11);
  std::printf("%d\n", compute_u_value(file_key, data).at(0));
}
