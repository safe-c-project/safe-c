// expect: 'Evil'
// An overloaded operator of an unvouched -isystem class reads out of bounds.
#include <unvouched.h>
int main() {
  unvouched::Evil e;
  return e[5];
}
