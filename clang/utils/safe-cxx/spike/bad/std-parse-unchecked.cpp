// expect: dereferencing 'n', which may hold an error here is not allowed in Safe C++
// parse returns an error for "12abc": check it before reading the number.
#include <safe/parse.hpp>
int main() {
  auto n = safe::parse<int>("12abc");
  return *n;
}
