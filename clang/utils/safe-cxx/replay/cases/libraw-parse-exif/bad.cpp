// project: LibRaw
// ref: https://github.com/LibRaw/LibRaw/commit/fd6330292501983ac75fe4162275794b18445bd9
// cause: CVE-2018-5809: a maker note of any length is read into a 512 byte array
#include <algorithm>
#include <array>
#include <cstdio>
#include <string>
#include <vector>

struct File {
  std::vector<char> bytes;
  std::size_t pos = 0;
  int get() { return pos < bytes.size() ? bytes[pos++] : -1; }
};

std::string read_line(File &file, std::size_t length) {
  std::array<char, 512> text = {};
  std::size_t n = 0;
  while (n + 1 < length) {
    const int c = file.get();
    if (c < 0 || c == '\n') break;
    text[n++] = static_cast<char>(c);
  }
  std::string line;
  for (std::size_t i = 0; i < n; i++) line.push_back(text[i]);
  return line;
}

double parse_maker_note(File &file, std::size_t length) {
  const std::string note = read_line(file, length);
  const std::size_t at = note.find("gain_r=");
  return at == std::string::npos ? 1.0 : static_cast<double>(note.size() - at);
}

int main() {
  File file;
  file.bytes.resize(3000, 'm');
  std::printf("%.1f\n", parse_maker_note(file, file.bytes.size()));
}
