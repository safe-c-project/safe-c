// expect: a std::shared_ptr deleter or allocator that holds a reference, view or iterator
// The deleter views a vector element; the vector is cleared before the deleter runs (no scope end).
#include <cstdio>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>
struct [[gsl::Pointer]] D {
  std::string_view s;
  D(std::string_view s) : s(s) {}
  void operator()(const int *) const { std::printf("%c\n", s[5]); }
};
int main() {
  std::vector<std::string> v{std::string(40, 'x')};
  std::shared_ptr<int> p(nullptr, D(v[0]));
  v.clear();
  p.reset();
  return 0;
}
