// expect: 'as_writable_bytes' is not allowed in Safe C++
// Writable bytes could put an invalid representation into a bool (#179).
#include <cstddef>
#include <span>
#include <vector>

int main() {
  std::vector<unsigned char> v{1, 2};
  auto raw = std::as_writable_bytes(std::span{v});
  if (!raw.empty())
    raw[0] = std::byte{2};
  return 0;
}
