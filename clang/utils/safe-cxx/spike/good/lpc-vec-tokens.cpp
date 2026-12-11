#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>
// A lexer returns std::vector<Token>: every token borrows the input, so the
// vector may not outlive it, and is read like the tokens themselves.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  int line = 0;
  explicit Token(std::string_view t, int l) : text(t), line(l) {}
};
// Elision: the result borrows the reference parameter.
std::vector<Token> lex(const std::string &s) {
  std::vector<Token> out;
  std::size_t pos = 0;
  while (pos < s.size()) {
    while (pos < s.size() && s[pos] == ' ')
      pos++;
    std::size_t start = pos;
    while (pos < s.size() && s[pos] != ' ')
      pos++;
    if (pos > start)
      out.push_back(Token(std::string_view(s).substr(start, pos - start), 1));
  }
  return out;
}
std::size_t total(const std::vector<Token> &v) {
  std::size_t n = 0;
  for (const Token &t : v)
    n += t.text.size();
  return n;
}
// The longest token borrows the input too, not the vector.
Token longest(const std::vector<Token> &v, const std::string &none) {
  Token best(none, 0);
  for (const Token &t : v)
    if (t.text.size() > best.text.size())
      best = t;
  return best;
}
int main() {
  std::string src = "let x = 42", more = "and more";
  std::vector<Token> toks = lex(src);
  // Tokens of two strings in one vector.
  std::vector<Token> both = lex(more);
  both.insert(both.end(), toks.begin(), toks.end());
  std::ranges::sort(both, [](const Token &a, const Token &b) {
    return a.text < b.text;
  });
  auto it = std::ranges::find_if(both, [](const Token &t) { return t.text == "x"; });
  std::string none = "";
  Token l = longest(toks, none);
  toks.clear();
  std::size_t n = total(both) + (it != both.end() ? it->text.size() : 0);
  return n == 7 + 7 + 1 && l.text == "let" ? 0 : 1;
}
