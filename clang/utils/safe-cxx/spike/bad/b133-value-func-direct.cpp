// expect: std::__value_func
// libc++ internals behind std::function, named directly: not one of function's members.
#include <functional>
#include <memory>
#include <string>
#include <string_view>
struct [[gsl::Pointer]] V {
  std::string_view s;
  V(std::string_view s) : s(s) {}
  int operator()() const { return s[5]; }
};
int main() {
  using VF = std::__function::__value_func<int()>;
  std::unique_ptr<VF> p;
  {
    std::string u(40, 'y');
    V v(u);
    p = std::make_unique<VF>(V(v));
  }
  return (*p)();
}
