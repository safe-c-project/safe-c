#include <array>
#include <cstddef>
#include <deque>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
// The operations of vector, array, deque and span on views: what goes in
// adds its borrows, what comes out (an element, a reference, an iterator, a
// span) carries them.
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
std::vector<Token> only(const std::string &a, const std::string &b) {
  std::vector<Token> v;
  if (!b.empty())
    v.push_back(Token(a));
  return v;
}
std::size_t sum(std::span<const Token> sp) {
  std::size_t n = 0;
  for (const Token &t : sp)
    n += t.text.size();
  return n;
}
int main() {
  std::string a = "alpha", b = "beta";
  std::vector<Token> v;
  v.push_back(Token(a));
  v.emplace_back(std::string_view(b));
  v.resize(3, Token(a));
  v[2] = Token(b);
  std::vector<Token> w = v;
  w.swap(v);
  std::swap(v, w);
  w = std::move(v);
  std::vector<Token> v2;
  v2.assign(2, Token(a));
  Token t = w.front();
  Token m = std::move(w.back());
  const Token &r = w[1];
  std::size_t n = r.text.size();
  std::vector<std::string_view> views;
  views.push_back(a);
  views.push_back(std::string_view(b));
  std::array<Token, 2> arr{Token(a), Token(b)};
  arr[0] = Token(b);
  std::deque<Token> d;
  d.push_back(Token(a));
  d.push_front(Token(b));
  std::vector<Entry> es;
  es.push_back(Entry(a, b));
  std::string_view k = es[0].k;
  std::vector<Token> o = only(a, std::string("a temporary that ends here, long"));
  n += t.text.size() + m.text.size() + views[1].size() + arr[0].text.size() +
       d.front().text.size() + k.size() + o[0].text.size() + sum(w) +
       sum(arr) + v2.size();
  return n == 4 + 5 + 4 + 4 + 4 + 4 + 5 + 5 + 13 + 8 + 2 ? 0 : 1;
}
