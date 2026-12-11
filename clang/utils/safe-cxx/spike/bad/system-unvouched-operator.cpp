// expect: 'Evil' is not allowed in Safe C++; it is not on the Safe C++ library list
// An overloaded operator of an unvouched -isystem class reads out of bounds.
#include <unvouched.h>
int main() {
  unvouched::Evil e;
  return e[5];
}
