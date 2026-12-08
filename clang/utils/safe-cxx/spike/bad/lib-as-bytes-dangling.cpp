// expect: stack memory associated with local variable 'local' is returned
// The byte view still borrows the string: returning it dangles (#179).
#include <cstddef>
#include <span>
#include <string>

std::span<const std::byte> dangling_bytes() {
  const std::string local = "abc";
  return std::as_bytes(std::span{local});
}

int main() { return static_cast<int>(dangling_bytes().size()); }
