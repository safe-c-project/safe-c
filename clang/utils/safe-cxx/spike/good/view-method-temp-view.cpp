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
// A method of a temporary view returns what the view borrows.
std::string_view word(const std::string &s) { return Token(s).text(); }
Token head(const std::string &s) { return Lexer(s).next(); }
int main() {
  std::string s = "ab";
  return (int)word(s).size() + (int)head(s).text().size();
}
