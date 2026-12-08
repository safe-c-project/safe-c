// safe::parse<T> (safe-cxx-std): the whole string is the number, or an
// error; unlike std::stoi, "12abc" and " 1" are errors and nothing throws.
// run:
#include <safe/parse.hpp>
#include <cstdint>
#include <string>
#include <string_view>
#include <system_error>

int main() {
  auto a = safe::parse<int>("42");
  auto b = safe::parse<long long>("-7");
  auto c = safe::parse<std::uint8_t>("255");
  if (!a || a.value() != 42 || !b || b.value() != -7 || !c || c.value() != 255)
    return 1;
  auto trailing = safe::parse<int>("12abc");
  auto space = safe::parse<int>(" 1");
  auto empty = safe::parse<int>("");
  auto plus = safe::parse<int>("+1");
  if (trailing || trailing.error() != std::errc::invalid_argument || space ||
      empty || plus)
    return 2;
  auto big = safe::parse<int>("99999999999");
  auto neg = safe::parse<unsigned>("-1");
  if (big || big.error() != std::errc::result_out_of_range || neg)
    return 3;
  std::string line = "port=8080";
  std::string_view v = line;
  auto port = safe::parse<std::uint16_t>(v.substr(5));
  if (!port || port.value() != 8080)
    return 4;
  auto d = safe::parse<double>("2.5");
  auto e = safe::parse<double>("1e3");
  auto f = safe::parse<double>("2.5x");
  if (!d || d.value() != 2.5 || !e || e.value() != 1000.0 || f)
    return 5;
  return 0;
}
