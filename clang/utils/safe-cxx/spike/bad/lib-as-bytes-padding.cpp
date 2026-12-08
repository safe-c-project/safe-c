// expect: std::as_bytes of a span that is not const, or of elements with padding
// The three bytes after tag are padding: reading them reads indeterminate
// values (#179).
#include <cstddef>
#include <span>
#include <vector>

struct Padded {
  char tag = 0;
  int value = 0;
};

std::size_t padded_bytes(const std::vector<Padded> &v) {
  std::size_t sum = 0;
  for (std::byte b : std::as_bytes(std::span{v}))
    sum += static_cast<unsigned char>(b);
  return sum;
}

int main() { return static_cast<int>(padded_bytes(std::vector<Padded>(2))); }
