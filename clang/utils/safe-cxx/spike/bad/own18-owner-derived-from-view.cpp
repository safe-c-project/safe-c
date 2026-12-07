// expect: returning a class that holds a reference, pointer, view or iterator
// Red team a38: An owner derived from a view class holds the view's borrow.
#include <string>
#include <string_view>
struct [[gsl::Pointer(char)]] sv_ref {
  std::string_view s;
  explicit sv_ref(std::string_view x [[clang::lifetimebound]]) : s(x) {}
  std::string_view get() const { return s; }
};
class [[gsl::Owner(int)]] holder : public sv_ref {
public:
  explicit holder(std::string_view x) : sv_ref(x) {}
};
holder make() {
  std::string t(100, 'y');
  return holder(t);
}
int main() {
  holder h = make();
  return h.get()[50];
}
