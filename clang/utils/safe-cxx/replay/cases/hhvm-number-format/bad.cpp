// project: HHVM
// ref: https://github.com/facebook/hhvm/commit/190ffdf6c8b1ec443be202c7d69e63a7e3da25e3
// cause: CVE-2018-6345: a formatting failure returns a length of -1, which is used as the length of the string
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

// Like snprintf: the length of the whole text, or -1 when it cannot be represented.
int format_fixed(std::vector<char> &out, long value, int decimals) {
  if (decimals < 0 || decimals > 1000000) return -1;
  std::string text = std::to_string(value);
  if (decimals > 0) text += "." + std::string(static_cast<std::size_t>(decimals), '0');
  for (std::size_t i = 0; i < std::min(out.size(), text.size()); i++) out[i] = text[i];
  return static_cast<int>(text.size());
}

std::string number_format(long value, int decimals) {
  std::vector<char> buffer(64);
  int length = format_fixed(buffer, value, decimals);
  if (length > 63) {
    buffer.resize(static_cast<std::size_t>(length));
    length = format_fixed(buffer, value, decimals);
  }
  const std::size_t size = static_cast<std::size_t>(length);
  std::string result;
  if (buffer[size - 1] == '.') return result;
  for (std::size_t i = 0; i < size; i++) result.push_back(buffer[i]);
  return result;
}

int main() {
  std::printf("%s\n", number_format(1234, 2).c_str());
  std::printf("%zu\n", number_format(1234, 2147483647).size());
}
