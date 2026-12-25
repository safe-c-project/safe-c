// project: LLVM (LLDB)
// ref: https://github.com/llvm/llvm-project/commit/8a85fe173645e065bddf16b885ddfd85cbc28883
// cause: an extractor refers to a buffer when created fresh but owns it when reused
#include <cstdio>
#include <memory>
#include <span>
#include <vector>

class DataExtractor {
public:
  explicit DataExtractor(std::span<const unsigned char> data) : data_(data) {}
  unsigned sum() const {
    unsigned n = 0;
    for (unsigned char c : data_) n += c;
    return n;
  }

private:
  std::span<const unsigned char> data_;
};

DataExtractor read_memory(std::size_t size) {
  std::vector<unsigned char> buffer(size, 7);
  return DataExtractor(buffer);
}

int main() {
  DataExtractor data = read_memory(512);
  std::printf("%u\n", data.sum());
}
