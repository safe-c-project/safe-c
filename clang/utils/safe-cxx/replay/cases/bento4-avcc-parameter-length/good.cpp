// project: Bento4
// ref: https://github.com/axiomatic-systems/Bento4/commit/53499d8d4c69142137c7c7f0097a444783fdeb90
// fix: CVE-2017-14646: check the cursor against the payload size
#include <cstdint>
#include <cstdio>
#include <span>
#include <vector>

struct AvccAtom {
  std::vector<std::vector<std::uint8_t>> sequence_parameters;

  explicit AvccAtom(std::span<const std::uint8_t> payload) {
    if (payload.size() < 6) return;
    const unsigned count = payload[5] & 31;
    std::size_t cursor = 6;
    for (unsigned i = 0; i < count; i++) {
      if (cursor + 2 > payload.size()) return;
      const std::size_t length = static_cast<std::size_t>(payload[cursor]) << 8 | payload[cursor + 1];
      cursor += 2;
      if (cursor + length > payload.size()) return;
      std::span<const std::uint8_t> set = payload.subspan(cursor, length);
      sequence_parameters.push_back(std::vector<std::uint8_t>(set.begin(), set.end()));
      cursor += length;
    }
  }
};

int main() {
  std::vector<std::uint8_t> payload(32, 1);
  payload[5] = 0xe1;
  payload[6] = 0;
  payload[7] = 200;
  AvccAtom atom{std::span<const std::uint8_t>(payload)};
  std::printf("%zu\n", atom.sequence_parameters.size());
}
