#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
// A lexer (a class with a lifetime parameter) hands out std::optional<Token>:
// the tokens borrow the input, not the lexer, so they outlive it.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
class [[clang::lifetime_params(src)]] Lexer {
  [[clang::lifetime(src)]] std::string_view src_;
  std::size_t pos_ = 0;

public:
  explicit Lexer(std::string_view s) : src_(s) {}
  std::optional<Token> next() {
    if (pos_ >= src_.size())
      return std::nullopt;
    Token t(src_.substr(pos_, 1));
    pos_++;
    return t;
  }
};
std::optional<Token> second(const std::string &s) {
  Lexer lx(s);
  lx.next();
  return lx.next();
}
int main() {
  std::string s = "abc";
  std::optional<Token> t = second(s);
  std::size_t n = 0;
  {
    Lexer lx(s);
    while (std::optional<Token> u = lx.next())
      n += u->text.size();
  }
  return t && t->text == "b" && n == 3 ? 0 : 1;
}
