// expect: dereferencing 'a', which may hold an error here is not allowed in Safe C++
// The true edge of a || b says only that one of them held: here a may be
// the error, and a->to_string() makes a temporary, which puts its
// destructor branch between the operands and the if.
// flags: -std=c++17
#include <safe/address.hpp>
#include <string>
int main() {
  auto a = safe::address::parse("nope", 1);
  if (!a || a->to_string() != "x")
    return a->port();
  return 0;
}
