#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
// A lexer hands out std::optional<Token>: each token borrows the input, and
// the optional is checked like the token itself.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  int line = 0;
  explicit Token(std::string_view t, int l) : text(t), line(l) {}
};
std::optional<Token> next(const std::string &s, std::size_t &pos) {
  while (pos < s.size() && s[pos] == ' ')
    pos++;
  if (pos >= s.size())
    return std::nullopt;
  std::size_t start = pos;
  while (pos < s.size() && s[pos] != ' ')
    pos++;
  return Token(std::string_view(s).substr(start, pos - start), 1);
}
// Elision: the result borrows the reference parameter.
std::optional<std::string_view> first_word(const std::string &s) {
  std::size_t pos = 0;
  std::optional<Token> t = next(s, pos);
  if (!t)
    return std::nullopt;
  return t->text;
}
// An element copied out keeps the borrow of the input, not of the optional.
Token or_default(const std::optional<Token> &o, const std::string &d) {
  if (o)
    return *o;
  return Token(d, 0);
}
int main() {
  std::string s = "let x = 42";
  std::size_t pos = 0, n = 0, words = 0;
  std::optional<Token> last;
  while (std::optional<Token> t = next(s, pos)) {
    n += t->text.size();
    words++;
    last = t;
  }
  std::string fallback = "none";
  Token l = or_default(last, fallback);
  last.reset();
  std::optional<std::string_view> w = first_word(s);
  return n == 7 && words == 4 && l.text == "42" && w && *w == "let" ? 0 : 1;
}
