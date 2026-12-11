// expect: a static or global that holds a reference, pointer, view or iterator
// A static view initialized from a local array outlives the first call.
#include <string_view>
int f() {
  const char buf[] = "hello";
  static std::string_view sv = buf;
  return sv[0];
}
int main() { f(); return f(); }
