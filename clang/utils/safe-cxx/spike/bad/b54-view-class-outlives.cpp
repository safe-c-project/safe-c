// expect: stack memory associated with local variable 's' is returned
#include <string>
#include <string_view>
#include <vector>
struct [[gsl::Pointer]] Parser {
  const std::string &str;
  Parser(const std::string &s) : str(s) {}
  char at(size_t i) const { return str[i]; }
};
Parser make() {
  std::string s(100, 'x');
  return Parser(s);
}
