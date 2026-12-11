// expect: a std::shared_ptr deleter or allocator that holds a reference, view or iterator
// Named lambda rule + deleter: a const ref parameter's view goes into a deleter that the caller keeps.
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
std::shared_ptr<int> keep(const std::string &s) {
  auto mk = [&s] { return std::shared_ptr<int>(nullptr, D(s)); };
  return mk();
}
int main() {
  std::shared_ptr<int> p = keep(std::string(40, 'x'));
  p.reset();
  return 0;
}
