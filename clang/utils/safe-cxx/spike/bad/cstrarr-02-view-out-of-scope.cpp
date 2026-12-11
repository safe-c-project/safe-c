// expect: local variable 'buf' does not live long enough
// A view of a string array used after the array's block ended.
#include <string_view>
int main() {
  std::string_view sv;
  {
    const char buf[] = "hello";
    sv = buf;
  }
  return sv[1];
}
