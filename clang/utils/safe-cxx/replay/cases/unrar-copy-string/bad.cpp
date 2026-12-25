// project: UnRAR
// ref: https://github.com/aawc/unrar/commit/0ff832d31470471803b175cfff4e40c1b08ee779
// cause: CVE-2017-20006: the guard band at the end of the window is the maximum match length, but filters add 3 to a match, so a copy near the end leaves the window
#include <cstdint>
#include <cstdio>
#include <vector>

constexpr std::size_t kMaxMatch = 0x1001;
constexpr std::size_t kMaxIncMatch = kMaxMatch + 3;

struct Unpack {
  std::vector<std::uint8_t> window;
  std::size_t unp_ptr = 0;
  explicit Unpack(std::size_t size) : window(size, 1) {}

  void copy_string(std::size_t length, std::size_t distance) {
    std::size_t source = unp_ptr - distance;
    const std::size_t limit = window.size() - kMaxMatch;
    if (source < limit && unp_ptr < limit) {
      while (length-- > 0) window[unp_ptr++] = window[source++];
      return;
    }
    while (length-- > 0) {
      window[unp_ptr] = window[source++ % window.size()];
      unp_ptr = (unp_ptr + 1) % window.size();
    }
  }
};

int main() {
  Unpack unpack(0x4000);
  unpack.unp_ptr = unpack.window.size() - kMaxMatch - 1;
  unpack.copy_string(kMaxIncMatch, 512);
  std::printf("%zu\n", unpack.unp_ptr);
}
