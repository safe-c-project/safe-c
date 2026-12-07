// expect: declarations that disagree about [[clang::lifetimes]]
#include <string>
#include <string_view>
[[clang::lifetimes(return = a)]] std::string_view pick(std::string_view a,
                                                       std::string_view b);
int main() {
  std::string a = "aaaa";
  std::string_view kv;
  {
    std::string b(60, 'b');
    kv = pick(a, b);
  }
  return kv[3];
}
[[clang::lifetimes(return = b)]] std::string_view pick(std::string_view a,
                                                       std::string_view b) {
  return b;
}
