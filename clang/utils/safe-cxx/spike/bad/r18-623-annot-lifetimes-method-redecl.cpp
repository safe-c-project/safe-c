// expect: declarations that disagree about [[clang::lifetimes]]
#include <string>
#include <string_view>
struct [[clang::lifetime_params(key, val)]] Entry {
  [[clang::lifetime(key)]] std::string_view k;
  [[clang::lifetime(val)]] std::string_view v;
  [[clang::lifetimes(key = a, val = b)]] Entry(std::string_view a,
                                               std::string_view b)
      : k(a), v(b) {}
  [[clang::lifetimes(return = key)]] std::string_view get() const;
};
int main() {
  std::string a = "aaaa";
  std::string_view kv;
  {
    std::string b(60, 'b');
    Entry e(a, b);
    kv = e.get();
  }
  return kv[3];
}
[[clang::lifetimes(return = val)]] std::string_view Entry::get() const {
  return v;
}
