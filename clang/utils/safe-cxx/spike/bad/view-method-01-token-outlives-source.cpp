// expect: stack memory associated with local variable 's' is returned
#include <cstddef>
#include <string>
#include <string_view>
class [[gsl::Pointer]] Token {
  std::string_view text_;
public:
  explicit Token(std::string_view t) : text_(t) {}
  std::string_view text() const { return text_; }
};
class [[gsl::Pointer]] Lexer {
  std::string_view src_;
  std::size_t pos_{};
public:
  explicit Lexer(std::string_view s) : src_(s) {}
  bool done() const { return pos_ >= src_.size(); }
  Token next() { Token t(src_.substr(pos_, 1)); pos_++; return t; }
};
std::string_view f() {
  std::string s = "abc";
  Lexer lx(s);
  Token t = lx.next();
  return t.text();
}
int main() { return (int)f().size(); }
