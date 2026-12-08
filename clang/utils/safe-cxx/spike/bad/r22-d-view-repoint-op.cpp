// expect: a method of a [[gsl::Pointer]] class that takes a reference or view
// r22 #150: a view class re-pointed by an operator at a temporary.
#include <string>
#include <r22/me.h>
int main() {
  std::string a(100, 'a');
  Ref r(a);
  r <<= std::string(100, 'b');
  return r.first();
}
