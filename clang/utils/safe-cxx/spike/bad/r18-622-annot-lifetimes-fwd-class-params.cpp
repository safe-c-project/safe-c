// expect: declarations of a class that disagree about [[clang::lifetime_params]]
#include <string>
#include <string_view>
struct [[clang::lifetime_params(p, q)]] Entry;
[[clang::lifetimes(p = a, q = a)]] Entry mk(std::string_view a,
                                            std::string_view b);
struct [[clang::lifetime_params(key, val)]] Entry {
  [[clang::lifetime(key)]] std::string_view k;
  [[clang::lifetime(val)]] std::string_view v;
  [[clang::lifetimes(key = a, val = b)]] Entry(std::string_view a,
                                               std::string_view b)
      : k(a), v(b) {}
  [[clang::lifetimes(return = val)]] std::string_view val() const { return v; }
};
int main() {
  std::string a = "aaaa";
  std::string_view kv;
  {
    std::string b(60, 'b');
    kv = mk(a, b).val();
  }
  return kv[3];
}
[[clang::lifetimes(key = a, val = b)]] Entry mk(std::string_view a,
                                                std::string_view b) {
  return Entry(a, b);
}
