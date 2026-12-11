// expect: building a view class without its constructor
#include <string>
#include <string_view>
#include <vector>
struct [[gsl::Pointer]] V {
  const std::string &s;
};
size_t f(const std::string &x) {
  V v{x};
  return v.s.size();
}
