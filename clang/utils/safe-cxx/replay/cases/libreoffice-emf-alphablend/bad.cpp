// project: LibreOffice
// ref: https://github.com/LibreOffice/core/commit/7485fc2a1484f31631f62f97e5c64c0ae74c6416
// cause: CVE-2016-10327: the bitmap header size from the file is larger than the V5 header, so the unsigned difference wraps and the target buffer is too small
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <vector>

constexpr std::uint32_t kV5HeaderSize = 124;
constexpr std::uint32_t kFileHeader = 14;

struct AlphaBlendRecord {
  std::uint32_t header_size = 0;
  std::uint32_t bits_size = 0;
  std::vector<std::uint8_t> data;
};

std::vector<std::uint8_t> read_alpha_blend(const AlphaBlendRecord &record) {
  if (record.header_size + record.bits_size > record.data.size()) return {};
  const std::uint32_t delta = kV5HeaderSize - record.header_size;
  const std::uint32_t target_size = record.header_size + delta + record.bits_size + kFileHeader;
  std::vector<std::uint8_t> target(target_size);
  for (std::uint32_t i = 0; i < record.header_size; i++) target[kFileHeader + i] = record.data[i];
  const std::uint32_t bits = kFileHeader + record.header_size + delta;
  for (std::uint32_t i = 0; i < record.bits_size; i++) target[bits + i] = record.data[record.header_size + i];
  return target;
}

int main() {
  AlphaBlendRecord record;
  record.header_size = 200;
  record.bits_size = 16;
  record.data.resize(216, 7);
  std::vector<std::uint8_t> bitmap = read_alpha_blend(record);
  std::printf("%zu\n", bitmap.size());
}
