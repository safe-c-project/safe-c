// expect: std::as_bytes of a span that is not const, or of elements with padding
// Only a std::span<const T> may be viewed as bytes (#179).
#include <span>
#include <vector>

int main() {
  std::vector<unsigned char> v{1, 2};
  std::span<unsigned char> s{v};
  return static_cast<int>(std::as_bytes(s).size());
}
