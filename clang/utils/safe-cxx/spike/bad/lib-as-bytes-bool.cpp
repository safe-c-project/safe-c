// expect: std::as_bytes of a span that is not const, or of elements with padding
// A bool's bytes: only one bit of each is its value (#179).
#include <array>
#include <span>

int main() {
  const std::array<bool, 2> flags{true, false};
  return static_cast<int>(std::as_bytes(std::span{flags}).size());
}
