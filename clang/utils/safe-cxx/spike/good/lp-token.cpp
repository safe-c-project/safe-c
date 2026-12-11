#include <cstddef>
#include <string>
#include <string_view>
// One lifetime parameter: a token borrows the text it was cut from, and its
// field may be read from outside.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  int line = 0;
  explicit Token(std::string_view t, int l) : text(t), line(l) {}
};
class [[clang::lifetime_params(src)]] Lexer {
  [[clang::lifetime(src)]] std::string_view src_;
  std::size_t pos_ = 0;

public:
  explicit Lexer(std::string_view s) : src_(s) {}
  bool done() const { return pos_ >= src_.size(); }
  Token next() {
    Token t(src_.substr(pos_, 1), 1);
    pos_++;
    return t;
  }
};
// The token borrows the input, not the lexer.
Token first(const std::string &s) {
  Lexer lx(s);
  return lx.next();
}
std::size_t count(const std::string &s) {
  Lexer lx(s);
  std::size_t n = 0;
  while (!lx.done()) {
    Token t = lx.next();
    n += t.text.size() + (std::size_t)t.line;
  }
  return n;
}
int main() {
  std::string s = "abc";
  Token t = first(s);
  return t.text == "a" && count(s) == 6 ? 0 : 1;
}
