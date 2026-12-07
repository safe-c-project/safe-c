#include <string>
#include <string_view>
struct [[clang::lifetime_params(key, val)]] Entry {
  [[clang::lifetime(key)]] std::string_view k;
  [[clang::lifetime(val)]] std::string_view v;
  [[clang::lifetimes(key = a, val = b)]] Entry(std::string_view a,
                                               std::string_view b);
  [[clang::lifetimes(return = key)]] std::string_view key() const;
};
int main() {
  std::string a = "aaaa";
  std::string_view kv;
  {
    std::string b = "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb";
    Entry e(a, b);
    kv = e.key();
  }
  return kv[0] == 'b';
}
