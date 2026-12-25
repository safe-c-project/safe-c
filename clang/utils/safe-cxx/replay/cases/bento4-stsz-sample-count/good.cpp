// project: Bento4
// ref: https://github.com/axiomatic-systems/Bento4/commit/5eb8cf89d724ccb0b4ce5f24171ec7c11f0a7647
// fix: CVE-2017-14643: check the count
#include <cstdint>
#include <cstdio>
#include <vector>

std::uint32_t read_u32(const std::vector<std::uint8_t> &bytes, std::size_t at) {
  return static_cast<std::uint32_t>(bytes[at]) << 24 | static_cast<std::uint32_t>(bytes[at + 1]) << 16 |
         static_cast<std::uint32_t>(bytes[at + 2]) << 8 | bytes[at + 3];
}

struct StszAtom {
  std::uint32_t sample_size = 0;
  std::uint32_t sample_count = 0;
  std::vector<std::uint32_t> entries;

  explicit StszAtom(const std::vector<std::uint8_t> &payload) {
    if (payload.size() < 8) return;
    sample_size = read_u32(payload, 0);
    sample_count = read_u32(payload, 4);
    if (sample_size != 0) return;
    if (sample_count > (payload.size() - 8) / 4) {
      sample_count = 0;
      return;
    }
    for (std::uint32_t i = 0; i < sample_count; i++) entries.push_back(read_u32(payload, 8 + std::size_t{i} * 4));
  }
};

int main() {
  std::vector<std::uint8_t> payload(24);
  payload[7] = 200;
  StszAtom atom(payload);
  std::printf("%zu\n", atom.entries.size());
}
