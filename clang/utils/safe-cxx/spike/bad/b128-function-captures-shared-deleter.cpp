// expect: a std::shared_ptr deleter or allocator that holds a reference, view or iterator
// std::function capturing a shared_ptr whose deleter views a dead string.
#include <cstdio>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
struct [[gsl::Pointer]] D {
  std::string_view s;
  D(std::string_view s) : s(s) {}
  void operator()(int *) const { std::printf("%c\n", s[5]); }
};
int main() {
  std::function<int()> f;
  {
    std::string t(40, 'x');
    std::shared_ptr<int> p(nullptr, D(t));
    f = [p] { return p ? 1 : 0; };
  }
  f = nullptr;
  return 0;
}
