// expect: a field holding a raw pointer, reference or view
#include <string>
#include <string_view>
#include <vector>
struct [[gsl::Pointer]] V {
  const std::string &s;
  V(const std::string &x) : s(x) {}
};
struct Owner {
  V v;
};
