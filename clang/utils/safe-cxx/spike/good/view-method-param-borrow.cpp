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
// A token from a lexer over a parameter borrows the parameter.
Token firstOf(std::string_view src) {
  Lexer lx(src);
  return lx.next();
}
std::string_view firstText(const std::string &s) {
  Token t = firstOf(s);
  return t.text();
}
int main() {
  std::string s = "ab";
  return (int)firstText(s).size();
}
