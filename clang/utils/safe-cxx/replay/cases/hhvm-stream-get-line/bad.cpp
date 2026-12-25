// project: HHVM
// ref: https://github.com/facebook/hhvm/commit/6e4dd9ec3f14b48170fc45dc9d13a3261765f994
// cause: CVE-2019-3557: the read function of a stream returns -1, and the caller adds it to its write position
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

struct File {
  virtual ~File() = default;
  virtual long read_impl(std::vector<char> &buffer, std::size_t at) = 0;
};

struct OutputFile : File {
  // php://output cannot be read.
  long read_impl(std::vector<char> &, std::size_t) override { return -1; }
};

struct StreamReader {
  std::vector<char> buffer = std::vector<char>(64);
  long write_position = 0;

  std::string get_line(File &file, char end) {
    write_position += file.read_impl(buffer, static_cast<std::size_t>(write_position));
    std::string line;
    if (write_position == 0) return line;
    std::size_t last = static_cast<std::size_t>(write_position) - 1;
    if (buffer[last] == end) last--;
    for (std::size_t i = 0; i <= last && i < buffer.size(); i++) line.push_back(buffer[i]);
    return line;
  }
};

int main() {
  OutputFile file;
  StreamReader reader;
  std::printf("%zu\n", reader.get_line(file, '\n').size());
}
