// std::source_location's names are C strings the compiler keeps for the whole run.
#include <cstdio>
#include <source_location>
#include <string>
#include <string_view>
int main() {
  auto loc = std::source_location::current();
  std::puts(loc.file_name());
  std::string f(loc.function_name());
  std::string_view v(loc.file_name());
  return v.empty() || f.empty() ? 1 : 0;
}
