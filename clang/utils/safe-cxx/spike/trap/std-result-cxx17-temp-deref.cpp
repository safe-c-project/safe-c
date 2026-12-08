// The compile-time check follows named results only: *f() on a temporary
// that holds an error stops the program, as hardened libc++'s std::expected
// does, instead of reading the error's bytes as a std::string.
// flags: -std=c++17
#include <safe/result.hpp>
#include <string>
#include <system_error>

static safe::result<std::string> name(bool ok) {
  if (!ok)
    return safe::fail(std::errc::invalid_argument);
  return std::string("x");
}

int main(int argc, char **) {
  return static_cast<int>((*name(argc > 5)).size());
}
