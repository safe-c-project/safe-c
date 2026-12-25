// project: Exiv2
// ref: https://github.com/Exiv2/exiv2/pull/844
// cause: CVE-2019-13110: offset + 2 wraps for a large offset, so the check passes and the count is read outside the file
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <vector>

using Bytes = std::vector<std::uint8_t>;

std::uint32_t get_u32(const Bytes &data, std::size_t at) {
  return data[at] | static_cast<std::uint32_t>(data[at + 1]) << 8 | static_cast<std::uint32_t>(data[at + 2]) << 16 |
         static_cast<std::uint32_t>(data[at + 3]) << 24;
}
std::uint32_t get_u16(const Bytes &data, std::size_t at) { return data[at] | static_cast<std::uint32_t>(data[at + 1]) << 8; }

std::uint32_t read_directory(const Bytes &data) {
  const std::uint32_t size = static_cast<std::uint32_t>(data.size());
  if (size < 4) throw std::runtime_error("corrupted metadata");
  std::uint32_t o = get_u32(data, size - 4);
  if (o + 2 > size) throw std::runtime_error("corrupted metadata");
  const std::uint32_t count = get_u16(data, o);
  o += 2;
  if (count * 10 > size - o) throw std::runtime_error("corrupted metadata");
  std::uint32_t tags = 0;
  for (std::uint32_t i = 0; i < count; i++) tags += get_u16(data, o + i * 10);
  return tags;
}

int main() {
  Bytes data(64, 0);
  for (std::size_t i = 60; i < 64; i++) data[i] = 0xff;
  data[60] = 0xfe;
  try {
    std::printf("%u\n", read_directory(data));
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}
