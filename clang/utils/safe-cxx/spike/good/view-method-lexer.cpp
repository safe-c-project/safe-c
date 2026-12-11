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
// The token borrows the string the lexer reads, not the lexer.
Token first(const std::string &s) { Lexer lx(s); return lx.next(); }
// A second next() changes the lexer, not the string the first token borrows.
std::size_t count(const std::string &s) {
  Lexer lx(s);
  Token a = lx.next();
  Token b = lx.next();
  return a.text().size() + b.text().size();
}
int main() {
  std::string s = "ab";
  return (int)first(s).text().size() + (int)count(s);
}
