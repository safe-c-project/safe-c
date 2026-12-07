// expect: __unsafe on a later declaration only
// The first declaration gives callers the view-method contract (the result
// borrows only the source); an __unsafe definition must not be trusted under it.
#include <cstddef>
#include <string>
#include <string_view>
#ifndef __SAFE_CXX__
#define __unsafe
#endif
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
  Pos pos() const;
};
__unsafe Pos Lexer::pos() const { return Pos(pos_); }
int main() {
  std::string s = "ab";
  Pos p = Lexer(s).pos();
  return (int)p.get();
}
