// expect: a method of a view class that takes a reference or view
// r22 #150: a view class re-pointed by a named method at a temporary.
#include <string>
#include <r22/me.h>
int main() {
  std::string a(100, 'a');
  Ref r(a);
  r.reset(std::string(100, 'b'));
  return r.first();
}
