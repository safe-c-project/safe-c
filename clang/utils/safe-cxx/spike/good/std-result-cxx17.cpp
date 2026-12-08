// safe::result before C++23 is safe-cxx-std's own class, not std::expected:
// the same user code builds, and *r and r-> are allowed once r is checked,
// as for std::expected (a check in a || chain with a temporary counts too).
// flags: -std=c++17
// run:
#include <safe/address.hpp>
#include <safe/parse.hpp>
#include <safe/result.hpp>
#include <string>
#include <system_error>

static safe::result<int> half(int v) {
  if (v % 2)
    return safe::fail(std::errc::invalid_argument);
  return v / 2;
}

static safe::result<void> even(int v) {
  if (v % 2)
    return safe::fail(std::errc::invalid_argument);
  return {};
}

int main() {
  static_assert(__cplusplus < 202002L, "this test is for the C++17 class");
  auto h = half(8);
  if (!h || *h != 4)
    return 1;
  auto odd = half(3);
  if (odd || odd.error() != std::errc::invalid_argument ||
      odd.value_or(-1) != -1)
    return 2;
  if (!even(2) || even(3).has_value())
    return 3;
  auto a = safe::address::parse("10.0.0.1", 80);
  if (!a || a->to_string() != "10.0.0.1:80" || a->port() != 80)
    return 4;
  safe::address copy = *a;
  auto n = safe::parse<unsigned>("12");
  if (!n.has_value())
    return 5;
  return copy.port() == 80 && *n == 12 ? 0 : 6;
}
