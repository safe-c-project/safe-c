// expect: a std::shared_ptr deleter or allocator that holds a reference, view or iterator
// std::any of a shared_ptr<int> whose deleter views a string: the any check sees no borrow.
#include <any>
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
  std::any a;
  {
    std::string t(40, 'x');
    a = std::shared_ptr<int>(nullptr, D(t));
  }
  a.reset();
  return 0;
}
