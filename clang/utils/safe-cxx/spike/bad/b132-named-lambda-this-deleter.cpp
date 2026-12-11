// expect: a std::shared_ptr deleter or allocator that holds a reference, view or iterator
// Const method's named lambda (captures this) builds a deleter viewing a member; the object dies first.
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
struct S {
  std::string n = std::string(40, 'x');
  std::shared_ptr<int> handle() const {
    auto mk = [this] { return std::shared_ptr<int>(nullptr, D(n)); };
    return mk();
  }
};
int main() {
  std::shared_ptr<int> p;
  {
    S s;
    p = s.handle();
  }
  p.reset();
  return 0;
}
