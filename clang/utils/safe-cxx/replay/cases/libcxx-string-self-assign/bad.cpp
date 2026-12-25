// project: LLVM (libc++)
// ref: https://github.com/llvm/llvm-project/commit/eec054bb4a74ed8605efc4c25ab7f046f665d0b3
// cause: a string is grown and then filled from a range that points into its own old buffer
#include <cstdio>
#include <span>
#include <vector>

class Text {
public:
  void assign(std::span<const char> range) {
    std::vector<char> grown;
    grown.reserve(range.size() + 1);
    buffer_ = std::move(grown);
    for (char c : range) buffer_.push_back(c);
  }
  std::span<const char> all() const { return buffer_; }
  std::size_t size() const { return buffer_.size(); }

private:
  std::vector<char> buffer_ = std::vector<char>(64, 'a');
};

int main() {
  Text t;
  t.assign(t.all());
  std::printf("%zu\n", t.size());
}
