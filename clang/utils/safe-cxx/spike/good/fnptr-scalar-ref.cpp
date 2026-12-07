// A call through a function pointer may pass references to numbers and enums: the callee cannot keep them or
// change what holds them (Circle's optional take_if tests pass a static bool invoke(int&) this way).
#include <optional>
#include <string>
#include <utility>
#include <vector>
enum class Color { Red, Green };
static bool small(int &x) { x += 1; return x < 10; }
static void paint(Color &c, const double &w, std::string s) { if (w > 0 && !s.empty()) c = Color::Green; }
template <class T, class P> std::optional<T> take_if(std::optional<T> &self, P p) {
  if (self) {
    T &x = *self;
    if (p(x))
      return std::exchange(self, std::optional<T>{});
  }
  return std::nullopt;
}
int main() {
  std::optional<int> o = 3;
  std::optional<int> t = take_if(o, small);
  std::vector<int> v{1, 2, 3};
  bool (*f)(int &) = small;
  int &r = v[1];
  f(r);
  f(v[0]);
  std::vector<Color> cs(2, Color::Red);
  void (*g)(Color &, const double &, std::string) = paint;
  g(cs[0], 1.5, "x");
  return (t && !o && v[0] == 2 && r == 3 && cs[0] == Color::Green) ? 0 : 1;
}
