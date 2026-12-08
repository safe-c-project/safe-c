// std::as_bytes on a std::span<const T> of plain elements: characters,
// std::byte, unsigned integers, a struct of those with no padding (#179).
// run:
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

struct Rgba {
  std::uint8_t r = 0, g = 0, b = 0, a = 0;
};

std::size_t byte_len_string(const std::string &s) {
  std::span<const std::byte> bytes = std::as_bytes(std::span{s});
  return bytes.size();
}

std::size_t byte_len_u8(const std::vector<std::uint8_t> &v) {
  std::span<const std::byte> bytes = std::as_bytes(std::span{v});
  return bytes.size();
}

std::size_t checksum(std::span<const std::byte> bytes) {
  std::size_t sum = 0;
  for (std::byte b : bytes)
    sum += static_cast<unsigned char>(b);
  return sum;
}

int main() {
  const std::string s = "abc";
  const std::vector<std::uint8_t> v{1, 2, 3, 4};
  const std::vector<std::uint32_t> w{1, 2};
  const std::array<Rgba, 2> px{{{1, 2, 3, 4}, {5, 6, 7, 8}}};
  const std::vector<std::byte> raw{std::byte{9}};
  const std::size_t n = byte_len_string(s) + byte_len_u8(v) +
                        std::as_bytes(std::span{w}).size() +
                        std::as_bytes(std::span{raw}).size();
  return n == 3 + 4 + 8 + 1 && checksum(std::as_bytes(std::span{px})) == 36
             ? 0
             : 1;
}
