// expect: a view class field that points into the object itself
// Self-referential view class: the token from a view method outlives the temporary lexer.
#include <cstddef>
#include <string>
#include <string_view>
class [[gsl::Pointer]] Pos {
  const std::size_t &n_;
public:
  explicit Pos(const std::size_t &n) : n_(n) {}
  std::size_t get() const { return n_; }
};
class [[gsl::Pointer]] Lexer {
  std::string_view src_;
  std::size_t pos_ = 0;
  const std::size_t &at_;
public:
  explicit Lexer(std::string_view s) : src_(s), at_(pos_) {}
  void step() { ++pos_; }
  Pos where() const { return Pos(at_); }
};
static Pos scan(const std::string &s) {
  Lexer lx(s);
  lx.step();
  return lx.where();
}
int main() {
  std::string s = "abc";
  Pos p = scan(s);
  return (int)p.get();
}
