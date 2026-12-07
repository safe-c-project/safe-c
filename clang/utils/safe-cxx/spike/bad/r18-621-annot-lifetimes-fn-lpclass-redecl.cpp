// expect: declarations that disagree about [[clang::lifetimes]]
#include <string>
#include <string_view>
struct [[clang::lifetime_params(key)]] Entry {
  [[clang::lifetime(key)]] std::string_view k;
  [[clang::lifetimes(key = a)]] Entry(std::string_view a) : k(a) {}
  [[clang::lifetimes(return = key)]] std::string_view key() const { return k; }
};
[[clang::lifetimes(key = a)]] Entry mk(std::string_view a, std::string_view b);
int main() {
  std::string a = "aaaa";
  std::string_view kv;
  {
    std::string b(60, 'b');
    kv = mk(a, b).key();
  }
  return kv[3];
}
[[clang::lifetimes(key = b)]] Entry mk(std::string_view a, std::string_view b) {
  return Entry(b);
}
