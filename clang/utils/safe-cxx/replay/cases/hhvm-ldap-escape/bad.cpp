// project: HHVM
// ref: https://github.com/facebook/hhvm/commit/abe0b29e4d3a610f9bc920b8be4ad8403364c2d4
// cause: CVE-2020-1916: three times the input size is computed in a type that is too small, so the result buffer is short
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

// The original size is a 32 bit int and needs a 700 MB input to wrap; 16 bits here keep the case small.
using Length = std::uint16_t;

std::size_t ldap_escape(const std::string &value) {
  const std::string hex = std::string("0123456789abcdef");
  const Length size = static_cast<Length>(value.size());
  const Length reserved = static_cast<Length>(3 * size);
  std::vector<char> result(reserved);
  std::size_t r = 0;
  for (Length i = 0; i < size; i++) {
    const unsigned char c = static_cast<unsigned char>(value[i]);
    if (c == '*' || c == '(' || c == ')') {
      result[r++] = '\\';
      result[r++] = hex[c >> 4];
      result[r++] = hex[c & 15];
    } else {
      result[r++] = static_cast<char>(c);
    }
  }
  return r;
}

int main() {
  std::printf("%zu\n", ldap_escape(std::string("cn=(admin)")));
  std::printf("%zu\n", ldap_escape(std::string(22000, '*')));
}
