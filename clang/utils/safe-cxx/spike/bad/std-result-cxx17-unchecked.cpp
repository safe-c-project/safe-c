// expect: dereferencing 'n', which may hold an error here is not allowed in Safe C++
// Before C++23 safe::result is its own class: *r on one that may hold an
// error is refused as for std::expected.
// flags: -std=c++17
#include <safe/parse.hpp>
int main() {
  auto n = safe::parse<int>("12abc");
  return *n;
}
