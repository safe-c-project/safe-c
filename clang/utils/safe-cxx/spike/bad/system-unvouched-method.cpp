// expect: 'Evil' is not allowed in Safe C++; it is not on the Safe C++ library list
// A member function of a class in an -isystem header that nobody vouched for
// reads out of bounds.
#include <unvouched.h>
int main() {
  unvouched::Evil e;
  return e.get(5);
}
