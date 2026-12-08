// expect: std::as_bytes of a span that is not const, or of elements with padding
// An enum's bytes: refused like bool, std::byte excepted (#179).
#include <array>
#include <span>

enum class Color : unsigned char { red, green };

int main() {
  const std::array<Color, 2> c{Color::red, Color::green};
  return static_cast<int>(std::as_bytes(std::span{c}).size());
}
