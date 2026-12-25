// project: Exiv2
// ref: https://github.com/Exiv2/exiv2/pull/518
// fix: CVE-2018-19107: check the length and the sum
#include <cstdint>
#include <cstdio>
#include <span>
#include <stdexcept>
#include <vector>

std::uint32_t get_u32(std::span<const std::uint8_t> data) {
  return static_cast<std::uint32_t>(data[0]) << 24 | static_cast<std::uint32_t>(data[1]) << 16 |
         static_cast<std::uint32_t>(data[2]) << 8 | data[3];
}

unsigned read_resources(std::span<const std::uint8_t> file) {
  std::uint32_t remaining = get_u32(file);
  if (remaining > file.size() - 4) throw std::runtime_error("corrupted metadata");
  std::size_t pos = 4;
  unsigned count = 0;
  while (remaining > 0) {
    const std::uint32_t size = get_u32(file.subspan(pos, 4));
    if (size > remaining - 4) throw std::runtime_error("corrupted metadata");
    pos += 4 + std::size_t{size};
    remaining -= 4 + size;
    count++;
  }
  return count;
}

int main() {
  std::vector<std::uint8_t> file(40);
  file[3] = 36;
  file[7] = 12;  // first resource: 12 bytes
  file[23] = 90; // second resource: longer than what remains
  try {
    std::printf("%u\n", read_resources(file));
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}
