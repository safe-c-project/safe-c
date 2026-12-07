// expect: parameter 's' does not live long enough
// A view class's delegating constructor may not pass a view of its by-value parameter to the constructor it delegates to.
#include <string>
#include <string_view>
struct [[gsl::Pointer]] V {
  std::string_view sv;
  V(std::string_view x) : sv(x) {}
  V(std::string s, int) : V(std::string_view(s)) {}
  char first() const { return sv[0]; }
};
int main() { V v(std::string(40, 'x'), 0); return v.first(); }
