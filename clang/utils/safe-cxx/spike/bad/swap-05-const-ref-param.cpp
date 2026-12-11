// expect: a swap, iter_swap or iter_move of our own
// A const reference parameter can bind a temporary converted from the other
// argument, here a view of it.
#include <string>
#include <string_view>
struct Text {
  std::string s;
};
struct [[gsl::Pointer]] Peek {
  std::string_view sv;
  Peek(const Text& t) : sv(t.s) {}
};
void swap(Text& a, const Peek& b) {
  a.s = std::string(100, 'x');
  a.s += b.sv;
}
int main() {
  Text t{std::string(40, 'y')};
  swap(t, t);
  return (int)t.s.size();
}
