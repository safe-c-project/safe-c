// safe::parse<T>: a number from text, all of it or an error.
//
// std::stoi and friends throw, skip leading spaces and stop at the first
// character that is not part of the number ("12abc" is 12). std::from_chars
// takes a pointer range, which checked code cannot form. parse<T> runs
// from_chars over the whole string_view and fails unless every character
// was used.
#pragma once
#include "config.hpp"

#include <charconv>
#include <expected>
#include <string_view>
#include <system_error>
#include <type_traits>

namespace safe {

// Integers in base 10 (an optional '-', no '+', no spaces), and floating
// point in std::chars_format::general. Errors: std::errc::invalid_argument
// (not a number, or text after it), std::errc::result_out_of_range.
template <class T>
  requires(std::is_arithmetic_v<T> && !std::is_same_v<T, bool>)
SAFE_CXX_VOUCHED std::expected<T, std::errc> parse(std::string_view s) {
  T v{};
  const char *end = s.data() + s.size();
  auto [p, ec] = std::from_chars(s.data(), end, v);
  if (ec != std::errc())
    return std::unexpected(ec);
  if (p != end)
    return std::unexpected(std::errc::invalid_argument);
  return v;
}

} // namespace safe
