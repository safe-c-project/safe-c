// expect: raw pointer passed to unchecked library function 'basic_string<0>'; only a strin
// A pointer variable from the array is not the array: it can be moved past the terminator.
#include <string>
int main() {
  const char buf[] = "hi";
  const char *p = buf;
  std::string s(p);
  return (int)s.size();
}
