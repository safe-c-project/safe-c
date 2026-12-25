// project: HHVM
// ref: https://github.com/facebook/hhvm/commit/08193b7f0cd3910256e00d599f0f3eb2519c44ca
// cause: CVE-2020-1918: a seek to a position before the start of the buffer is accepted and the next read starts there
#include <cstdio>
#include <string>
#include <vector>

class MemFile {
public:
  explicit MemFile(const std::string &content) {
    for (char c : content) data.push_back(c);
  }

  bool seek(long offset, bool from_end) {
    const long target = from_end ? static_cast<long>(data.size()) + offset : offset;
    if (target > static_cast<long>(data.size())) return false;
    cursor = target;
    return true;
  }

  std::string read(long length) {
    std::string out;
    const long remaining = static_cast<long>(data.size()) - cursor;
    if (remaining < length) length = remaining;
    for (long i = 0; i < length; i++) out.push_back(data[static_cast<std::size_t>(cursor + i)]);
    cursor += length;
    return out;
  }

private:
  std::vector<char> data;
  long cursor = 0;
};

int main() {
  MemFile file(std::string("data:text/plain,hello"));
  file.seek(-24, true);
  std::printf("%zu\n", file.read(8).size());
}
