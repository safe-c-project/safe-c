#include <string_view>
struct [[clang::lifetime_params(key, val)]] Entry {
  [[clang::lifetime(key)]] std::string_view k;
  [[clang::lifetime(val)]] std::string_view v;
  [[clang::lifetimes(key = b, val = a)]] Entry(std::string_view a,
                                               std::string_view b);
  [[clang::lifetimes(return = key)]] std::string_view key() const;
};
Entry::Entry(std::string_view a, std::string_view b) : k(b), v(a) {}
std::string_view Entry::key() const { return k; }
