// project: Bento4
// ref: https://github.com/axiomatic-systems/Bento4/commit/22192de5367fa0cee985917f092be4060b7c00b0
// cause: CVE-2017-14642: an atom smaller than its fixed fields makes the size of the name wrap to minus one, so the terminator lands outside the buffer
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

constexpr std::uint32_t kFullHeader = 12;

struct Stream {
  std::vector<std::uint8_t> bytes;
  std::size_t pos = 0;
  std::uint8_t read() { return pos < bytes.size() ? bytes[pos++] : 0; }
};

struct HdlrAtom {
  std::string name;

  HdlrAtom(std::uint32_t size, Stream &stream) {
    const std::uint32_t name_size = size - (kFullHeader + 20);
    if (name_size == 0) return;
    std::vector<char> buffer(name_size + 1);
    for (std::uint32_t i = 0; i < name_size && stream.pos < stream.bytes.size(); i++)
      buffer[i] = static_cast<char>(stream.read());
    buffer[name_size] = '\0';
    name = std::string(buffer.begin(), buffer.end());
  }
};

int main() {
  Stream stream;
  stream.bytes.resize(8, 'n');
  HdlrAtom atom(31, stream);
  std::printf("%zu\n", atom.name.size());
}
