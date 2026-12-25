// project: WAVM
// ref: https://github.com/WAVM/WAVM/commit/2de6cf70c5ef31e22ed119a25ac2daeefd3d18a1
// cause: CVE-2018-17292: the four byte magic number is read from a file that may be shorter
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

constexpr std::uint32_t kWasmMagic = 0x6d736100;

std::uint32_t read_magic(const std::vector<std::uint8_t> &bytes) {
  std::uint32_t magic = 0;
  for (std::size_t i = 0; i < 4; i++) magic |= static_cast<std::uint32_t>(bytes[i]) << (8 * i);
  return magic;
}

std::string load_module(const std::vector<std::uint8_t> &bytes) {
  // A file that starts with the magic number is binary, any other file is text.
  if (read_magic(bytes) == kWasmMagic) return std::string("binary");
  std::string text;
  for (std::uint8_t b : bytes) text.push_back(static_cast<char>(b));
  return text;
}

int main() {
  std::vector<std::uint8_t> binary = {0, 0x61, 0x73, 0x6d, 1, 0, 0, 0};
  std::vector<std::uint8_t> tiny = {'(', ')'};
  std::printf("%s\n", load_module(binary).c_str());
  std::printf("%s\n", load_module(tiny).c_str());
}
