// project: LLVM (libc++)
// ref: https://github.com/llvm/llvm-project/commit/eec054bb4a74ed8605efc4c25ab7f046f665d0b3
// fix: build the new contents first
#include <cstdio>
#include <span>
#include <vector>

class Text {
public:
  void assign(std::span<const char> range) {
    std::vector<char> grown;
    grown.reserve(range.size() + 1);
    for (char c : range) grown.push_back(c);
    buffer_ = std::move(grown);
  }
  std::span<const char> all() const { return buffer_; }
  std::size_t size() const { return buffer_.size(); }

private:
  std::vector<char> buffer_ = std::vector<char>(64, 'a');
};

int main() {
  Text t;
  std::vector<char> copy;
  for (char c : t.all()) copy.push_back(c);
  t.assign(copy);
  std::printf("%zu\n", t.size());
}
