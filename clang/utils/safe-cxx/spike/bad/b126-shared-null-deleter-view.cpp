// expect: a std::shared_ptr deleter or allocator that holds a reference, view or iterator
// shared_ptr(nullptr, D) keeps D in the control block, out of the type.
#include <cstdio>
#include <memory>
#include <string>
#include <string_view>
struct [[gsl::Pointer]] D {
  std::string_view s;
  D(std::string_view s) : s(s) {}
  void operator()(int *) const { std::printf("%c\n", s[5]); }
};
int main() {
  std::shared_ptr<int> p;
  {
    std::string t(40, 'x');
    p = std::shared_ptr<int>(nullptr, D(t));
  }
  p.reset();
  return 0;
}
