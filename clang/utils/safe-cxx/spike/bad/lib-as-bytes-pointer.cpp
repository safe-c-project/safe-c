// expect: std::as_bytes of a span that is not const, or of elements with padding
// The bytes of a struct holding a pointer show an address (#179).
#include <array>
#include <cstddef>
#include <span>
#include <string>

struct Named {
  std::string name;
};

int main() {
  const std::array<Named, 1> a{};
  std::size_t sum = 0;
  for (std::byte b : std::as_bytes(std::span{a}))
    sum += static_cast<unsigned char>(b);
  return static_cast<int>(sum);
}
