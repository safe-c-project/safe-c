// project: HHVM
// ref: https://github.com/facebook/hhvm/commit/08193b7f0cd3910256e00d599f0f3eb2519c44ca
// cause: CVE-2020-1917: the terminating zero is stored directly instead of with the function that grows the buffer
#include <cstdio>
#include <string>
#include <vector>

class FormatBuffer {
public:
  FormatBuffer() : text(8) {}

  void append(char c) {
    if (position == text.size()) text.resize(text.size() * 2);
    text[position++] = c;
  }

  std::size_t finish() {
    text[position] = '\0';
    return position;
  }

private:
  std::vector<char> text;
  std::size_t position = 0;
};

std::size_t format_tag(const std::string &name, int value) {
  FormatBuffer buffer;
  for (char c : name) buffer.append(c);
  buffer.append('=');
  for (char c : std::to_string(value)) buffer.append(c);
  return buffer.finish();
}

int main() {
  std::printf("%zu\n", format_tag(std::string("ISO"), 5));
  std::printf("%zu\n", format_tag(std::string("ExposureTime"), 100)); // exactly 16 characters
}
