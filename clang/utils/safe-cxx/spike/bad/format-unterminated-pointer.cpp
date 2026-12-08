// expect: a pointer, string literal or iterator forwarded to a constructor is not allowed
// A format argument may be a literal or a c_str(), not a buffer without a NUL.
#include <print>
#include <vector>
int main() {
  std::vector<char> v{'a', 'b'};
  std::println("{}", v.data());
}
