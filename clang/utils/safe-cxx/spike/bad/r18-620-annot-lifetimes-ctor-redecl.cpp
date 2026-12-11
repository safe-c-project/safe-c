// expect: declarations that disagree about [[clang::lifetimes]]
#include <string>
#include <string_view>
struct [[clang::lifetime_params(key)]] Entry {
  [[clang::lifetime(key)]] std::string_view k;
  [[clang::lifetimes(key = a)]] Entry(std::string_view a, std::string_view b);
  [[clang::lifetimes(return = key)]] std::string_view key() const { return k; }
};
int main() {
  std::string a = "aaaa";
  std::string_view kv;
  {
    std::string b(60, 'b');
    Entry e(a, b);
    kv = e.key();
  }
  return kv[3];
}
[[clang::lifetimes(key = b)]] Entry::Entry(std::string_view a,
                                           std::string_view b)
    : k(b) {}
