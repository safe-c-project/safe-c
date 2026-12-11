// expect: handing out the view object a reference parameter refers to, rather than what that view borrows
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
  std::size_t pos_{};

public:
  explicit Lexer(std::string_view s) : src_(s) {}
  const std::size_t &posRef() const { return pos_; }
};
class [[gsl::Pointer]] P2 {
  const std::size_t &n_;

public:
  explicit P2(const Lexer &l) : n_(l.posRef()) {}
  std::size_t get() const { return n_; }
};
int main() {
  std::string s = "ab";
  P2 p{Lexer(s)};
  return (int)p.get();
}
