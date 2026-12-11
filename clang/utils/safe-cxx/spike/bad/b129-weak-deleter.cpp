// expect: a std::shared_ptr deleter or allocator that holds a reference, view or iterator
// weak_ptr kept; the deleter runs when the last shared_ptr goes, after the string.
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
  std::weak_ptr<int> w;
  std::shared_ptr<int> keep;
  {
    std::string t(40, 'x');
    keep = std::shared_ptr<int>(nullptr, D(t));
    w = keep;
  }
  keep.reset();
  return w.expired() ? 0 : 1;
}
