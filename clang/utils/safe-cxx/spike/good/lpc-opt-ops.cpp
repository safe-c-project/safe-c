#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
// The operations of std::optional on views: each adds the borrows of what
// goes in, and what comes out carries them.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
struct [[clang::lifetime_params(key, val)]] Entry {
  [[clang::lifetime(key)]] std::string_view k;
  [[clang::lifetime(val)]] std::string_view v;
  [[clang::lifetimes(key = a, val = b)]]
  Entry(std::string_view a, std::string_view b) : k(a), v(b) {}
};
[[clang::lifetimes(return = a)]]
std::optional<Token> pick(const std::string &a, const std::string &b) {
  if (b.empty())
    return std::nullopt;
  return Token(a);
}
int main() {
  std::string a = "alpha", b = "beta";
  std::optional<Token> o = Token(a);
  std::optional<Token> p;
  p.emplace(std::string_view(b));
  std::swap(o, p);
  o.swap(p);
  *o = Token(b);
  o.value() = Token(a);
  std::optional<Token> q = o;
  q = std::move(p);
  Token t = o.value_or(Token(b));
  Token m = std::move(*q);
  std::optional<std::string_view> w = std::string_view(a);
  w = std::string_view(b);
  std::optional<Entry> e = Entry(a, b);
  std::string_view k = e->k;
  // The contract ties the result to a only: b may be a temporary.
  std::optional<Token> r = pick(a, std::string("a temporary that ends here, long"));
  q.reset();
  std::size_t n = t.text.size() + m.text.size() + w->size() + k.size() +
                  (r ? r->text.size() : 0) + (o->text == "alpha");
  return n == 5 + 4 + 4 + 5 + 5 + 1 ? 0 : 1;
}
