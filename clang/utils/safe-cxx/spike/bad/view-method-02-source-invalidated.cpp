// expect: 't' points into 's', which a later call may move or free before 't' is used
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
int main() {
  std::string s = "ab";
  Lexer lx(s);
  Token t = lx.next();
  s += "a much longer string that reallocates the buffer";
  return (int)t.text().size();
}
