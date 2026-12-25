// project: LibRaw
// ref: https://github.com/LibRaw/LibRaw/commit/efd8cfabb93fd0396266a7607069901657c082e3
// cause: CVE-2018-10528: a property name of any length is copied into a 100 byte array until its terminator
#include <array>
#include <cstdint>
#include <cstdio>
#include <span>
#include <string>
#include <vector>

struct Property {
  std::vector<std::uint16_t> name;
  std::vector<std::uint16_t> value;
};

void utf2char(const std::vector<std::uint16_t> &text, std::span<char> buffer) {
  std::size_t n = 0;
  while (text[n] != 0) {
    buffer[n] = static_cast<char>(text[n] & 0xff);
    n++;
  }
  buffer[n] = '\0';
}

std::vector<std::uint16_t> widen(const std::string &text) {
  std::vector<std::uint16_t> wide;
  for (char c : text) wide.push_back(static_cast<std::uint16_t>(c));
  wide.push_back(0);
  return wide;
}

int main() {
  Property property;
  property.name = widen(std::string("ISO"));
  property.value = widen(std::string(180, '8'));
  std::array<char, 100> name = {};
  std::array<char, 100> value = {};
  utf2char(property.name, name);
  utf2char(property.value, value);
  std::printf("%c %c\n", name[0], value[98]);
}
