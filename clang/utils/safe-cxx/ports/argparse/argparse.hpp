/*
  __ _ _ __ __ _ _ __   __ _ _ __ ___  ___
 / _` | '__/ _` | '_ \ / _` | '__/ __|/ _ \ Argument Parser for Modern C++
| (_| | | | (_| | |_) | (_| | |  \__ \  __/ http://github.com/p-ranav/argparse
 \__,_|_|  \__, | .__/ \__,_|_|  |___/\___|
           |___/|_|

Licensed under the MIT License <http://opensource.org/licenses/MIT>.
SPDX-License-Identifier: MIT
Copyright (c) 2019-2022 Pranav Srinivas Kumar <pranav.srinivas.kumar@gmail.com>
and other contributors.

Permission is hereby  granted, free of charge, to any  person obtaining a copy
of this software and associated  documentation files (the "Software"), to deal
in the Software  without restriction, including without  limitation the rights
to  use, copy,  modify, merge,  publish, distribute,  sublicense, and/or  sell
copies  of  the Software,  and  to  permit persons  to  whom  the Software  is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE  IS PROVIDED "AS  IS", WITHOUT WARRANTY  OF ANY KIND,  EXPRESS OR
IMPLIED,  INCLUDING BUT  NOT  LIMITED TO  THE  WARRANTIES OF  MERCHANTABILITY,
FITNESS FOR  A PARTICULAR PURPOSE AND  NONINFRINGEMENT. IN NO EVENT  SHALL THE
AUTHORS  OR COPYRIGHT  HOLDERS  BE  LIABLE FOR  ANY  CLAIM,  DAMAGES OR  OTHER
LIABILITY, WHETHER IN AN ACTION OF  CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE  OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/
#pragma once

// __unsafe is predefined under -fsafe-cxx; to other compilers it is nothing.
#ifndef __SAFE_CXX__
#define __unsafe
#endif

// Code built against both this port and upstream argparse can test this to
// pick the port's spelling where the API changed (see PORT.md).
#define ARGPARSE_SAFE_CXX_PORT 1

#include <cerrno>

#ifndef ARGPARSE_MODULE_USE_STD_MODULE
#include <algorithm>
#include <any>
#include <array>
#include <set>
#include <charconv>
#include <cstdlib>
#include <functional>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <limits>
#include <list>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>
#include <filesystem>
#if defined(__has_include)
#  if __has_include(<format>)
#    include <format>
#  endif
#endif
#endif

// std::format support requires C++20 and a standard library that actually
// defines std::formatter (merely finding the <format> header isn't enough,
// since e.g. libc++ ships the header even in C++17 mode with no contents).
#if defined(__cpp_lib_format)
#  define ARGPARSE_HAS_STD_FORMAT 1
#endif

#ifndef ARGPARSE_CUSTOM_STRTOF
#define ARGPARSE_CUSTOM_STRTOF strtof
#endif

#ifndef ARGPARSE_CUSTOM_STRTOD
#define ARGPARSE_CUSTOM_STRTOD strtod
#endif

#ifndef ARGPARSE_CUSTOM_STRTOLD
#define ARGPARSE_CUSTOM_STRTOLD strtold
#endif

namespace argparse {

namespace details { // namespace for helper methods

template <typename T, typename = void>
struct HasContainerTraits : std::false_type {};

template <> struct HasContainerTraits<std::string> : std::false_type {};

template <> struct HasContainerTraits<std::string_view> : std::false_type {};

template <typename T>
struct HasContainerTraits<
    T, std::void_t<typename T::value_type, decltype(std::declval<T>().begin()),
                   decltype(std::declval<T>().end()),
                   decltype(std::declval<T>().size())>> : std::true_type {};

template <typename T>
inline constexpr bool IsContainer = HasContainerTraits<T>::value;

template <typename T, typename = void>
struct HasStreamableTraits : std::false_type {};

template <typename T>
struct HasStreamableTraits<
    T,
    std::void_t<decltype(std::declval<std::ostream &>() << std::declval<T>())>>
    : std::true_type {};

template <typename T>
inline constexpr bool IsStreamable = HasStreamableTraits<T>::value;

constexpr std::size_t repr_max_container_size = 5;

template <typename T> std::string repr(T const &val) {
  if constexpr (std::is_same_v<T, bool>) {
    return val ? "true" : "false";
  } else if constexpr (std::is_convertible_v<T, std::string_view>) {
    // Not '"' + string: char + string calls string::insert at an iterator,
    // which the system libc++ does not export for the bounded iterators
    // that -fsafe-cxx turns on, so the program would not link.
    std::string out = "\"";
    out += std::string_view{val};
    out += '"';
    return out;
  } else if constexpr (IsContainer<T>) {
    std::stringstream out;
    out << "{";
    const auto size = static_cast<std::size_t>(val.size());
    // Safe C++ bans std::next/std::prev on container iterators: walk the
    // container once, printing the first few elements and the last.
    const std::size_t shown = std::min<std::size_t>(size, repr_max_container_size);
    std::size_t i = 0;
    for (const auto &v : val) {
      if (i == 0 && size > 1) {
        out << repr(v);
      } else if (i > 0 && i + 1 < shown) {
        out << " " << repr(v);
      }
      if (i + 1 == size) {
        if (size > 1) {
          out << (size <= repr_max_container_size ? " " : "...");
        }
        out << repr(v);
      }
      ++i;
    }
    out << "}";
    return out.str();
  } else if constexpr (IsStreamable<T>) {
    std::stringstream out;
    out << val;
    return out.str();
  } else {
    return "<not representable>";
  }
}

namespace {

template <typename T> constexpr bool standard_signed_integer = false;
template <> constexpr bool standard_signed_integer<signed char> = true;
template <> constexpr bool standard_signed_integer<short int> = true;
template <> constexpr bool standard_signed_integer<int> = true;
template <> constexpr bool standard_signed_integer<long int> = true;
template <> constexpr bool standard_signed_integer<long long int> = true;

template <typename T> constexpr bool standard_unsigned_integer = false;
template <> constexpr bool standard_unsigned_integer<unsigned char> = true;
template <> constexpr bool standard_unsigned_integer<unsigned short int> = true;
template <> constexpr bool standard_unsigned_integer<unsigned int> = true;
template <> constexpr bool standard_unsigned_integer<unsigned long int> = true;
template <>
constexpr bool standard_unsigned_integer<unsigned long long int> = true;

} // namespace

constexpr int radix_2 = 2;
constexpr int radix_8 = 8;
constexpr int radix_10 = 10;
constexpr int radix_16 = 16;

template <typename T>
constexpr bool standard_integer =
    standard_signed_integer<T> || standard_unsigned_integer<T>;

template <class CharT, class Traits>
constexpr bool starts_with(std::basic_string_view<CharT, Traits> prefix,
                           std::basic_string_view<CharT, Traits> s) noexcept {
  return s.substr(0, prefix.size()) == prefix;
}

enum class chars_format {
  scientific = 0xf1,
  fixed = 0xf2,
  hex = 0xf4,
  binary = 0xf8,
  general = fixed | scientific
};

// Safe C++ bans a field holding a view, so the rest of the text is a copy.
struct ConsumeBinaryPrefixResult {
  bool is_binary = false;
  std::string rest;
};

inline auto consume_binary_prefix(std::string_view s)
    -> ConsumeBinaryPrefixResult {
  if (starts_with(std::string_view{"0b"}, s) ||
      starts_with(std::string_view{"0B"}, s)) {
    s.remove_prefix(2);
    return {true, std::string(s)};
  }
  return {false, std::string(s)};
}

struct ConsumeHexPrefixResult {
  bool is_hexadecimal = false;
  std::string rest;
};

inline auto consume_hex_prefix(std::string_view s)
    -> ConsumeHexPrefixResult {
  if (starts_with(std::string_view{"0x"}, s) ||
      starts_with(std::string_view{"0X"}, s)) {
    s.remove_prefix(2);
    return {true, std::string(s)};
  }
  return {false, std::string(s)};
}

inline int digit_value(char c) {
  if (c >= '0' && c <= '9') {
    return c - '0';
  }
  if (c >= 'a' && c <= 'z') {
    return c - 'a' + 10;
  }
  if (c >= 'A' && c <= 'Z') {
    return c - 'A' + 10;
  }
  return 99;
}

// std::from_chars takes a raw pointer range, which Safe C++ bans. This is
// the same grammar: a '-' only for signed types, then one or more digits of
// the radix, with overflow reported after all the digits are read.
template <class T, auto Param>
inline auto do_from_chars(std::string_view s) -> T {
  using U = unsigned long long;
  std::size_t pos = 0;
  bool negative = false;
  if constexpr (std::is_signed_v<T>) {
    if (!s.empty() && s[0] == '-') {
      negative = true;
      pos = 1;
    }
  }
  const U limit = negative
                      ? static_cast<U>((std::numeric_limits<T>::max)()) + 1
                      : static_cast<U>((std::numeric_limits<T>::max)());
  const auto base = static_cast<U>(Param);
  U magnitude = 0;
  bool overflow = false;
  const std::size_t digits_start = pos;
  while (pos < s.size() &&
         static_cast<U>(digit_value(s[pos])) < base) {
    const auto d = static_cast<U>(digit_value(s[pos]));
    if (magnitude > (limit - d) / base) {
      overflow = true;
    } else {
      magnitude = magnitude * base + d;
    }
    ++pos;
  }
  if (pos == digits_start) {
    throw std::invalid_argument{"pattern '" + std::string(s) + "' not found"};
  }
  if (overflow) {
    throw std::range_error{"'" + std::string(s) + "' not representable"};
  }
  if (pos != s.size()) {
    throw std::invalid_argument{"pattern '" + std::string(s) +
                                "' does not match to the end"};
  }
  if (negative) {
    if (magnitude == limit) {
      return (std::numeric_limits<T>::min)();
    }
    return static_cast<T>(-static_cast<T>(magnitude));
  }
  return static_cast<T>(magnitude);
}

template <class T, auto Param = 0> struct parse_number {
  auto operator()(std::string_view s) -> T {
    return do_from_chars<T, Param>(s);
  }
};

template <class T> struct parse_number<T, radix_2> {
  auto operator()(std::string_view s) -> T {
    if (auto [ok, rest] = consume_binary_prefix(s); ok) {
      return do_from_chars<T, radix_2>(rest);
    }
    throw std::invalid_argument{"pattern not found"};
  }
};

template <class T> struct parse_number<T, radix_16> {
  auto operator()(std::string_view s) -> T {
    if (starts_with(std::string_view{"0x"}, s) ||
        starts_with(std::string_view{"0X"}, s)) {
      if (auto [ok, rest] = consume_hex_prefix(s); ok) {
        try {
          return do_from_chars<T, radix_16>(rest);
        } catch (const std::invalid_argument &err) {
          throw std::invalid_argument("Failed to parse '" + std::string(s) +
                                      "' as hexadecimal: " + err.what());
        } catch (const std::range_error &err) {
          throw std::range_error("Failed to parse '" + std::string(s) +
                                 "' as hexadecimal: " + err.what());
        }
      }
    } else {
      // Allow passing hex numbers without prefix
      // Shape 'x' already has to be specified
      try {
        return do_from_chars<T, radix_16>(s);
      } catch (const std::invalid_argument &err) {
        throw std::invalid_argument("Failed to parse '" + std::string(s) +
                                    "' as hexadecimal: " + err.what());
      } catch (const std::range_error &err) {
        throw std::range_error("Failed to parse '" + std::string(s) +
                               "' as hexadecimal: " + err.what());
      }
    }

    throw std::invalid_argument{"pattern '" + std::string(s) +
                                "' not identified as hexadecimal"};
  }
};

template <class T> struct parse_number<T> {
  auto operator()(std::string_view s) -> T {
    auto [ok, rest] = consume_hex_prefix(s);
    if (ok) {
      try {
        return do_from_chars<T, radix_16>(rest);
      } catch (const std::invalid_argument &err) {
        throw std::invalid_argument("Failed to parse '" + std::string(s) +
                                    "' as hexadecimal: " + err.what());
      } catch (const std::range_error &err) {
        throw std::range_error("Failed to parse '" + std::string(s) +
                               "' as hexadecimal: " + err.what());
      }
    }

    auto [ok_binary, rest_binary] = consume_binary_prefix(s);
    if (ok_binary) {
      try {
        return do_from_chars<T, radix_2>(rest_binary);
      } catch (const std::invalid_argument &err) {
        throw std::invalid_argument("Failed to parse '" + std::string(s) +
                                    "' as binary: " + err.what());
      } catch (const std::range_error &err) {
        throw std::range_error("Failed to parse '" + std::string(s) +
                               "' as binary: " + err.what());
      }
    }

    if (starts_with(std::string_view{"0"}, s)) {
      try {
        return do_from_chars<T, radix_8>(rest);
      } catch (const std::invalid_argument &err) {
        throw std::invalid_argument("Failed to parse '" + std::string(s) +
                                    "' as octal: " + err.what());
      } catch (const std::range_error &err) {
        throw std::range_error("Failed to parse '" + std::string(s) +
                               "' as octal: " + err.what());
      }
    }

    try {
      return do_from_chars<T, radix_10>(rest);
    } catch (const std::invalid_argument &err) {
      throw std::invalid_argument("Failed to parse '" + std::string(s) +
                                  "' as decimal integer: " + err.what());
    } catch (const std::range_error &err) {
      throw std::range_error("Failed to parse '" + std::string(s) +
                             "' as decimal integer: " + err.what());
    }
  }
};

namespace {

template <class T> inline const auto generic_strtod = nullptr;
template <> inline const auto generic_strtod<float> = ARGPARSE_CUSTOM_STRTOF;
template <> inline const auto generic_strtod<double> = ARGPARSE_CUSTOM_STRTOD;
template <>
inline const auto generic_strtod<long double> = ARGPARSE_CUSTOM_STRTOLD;

template <class T> struct StrtodResult {
  T value{};
  std::size_t consumed = 0;
  bool out_of_range = false;
};

// strtod says where it stopped through a char** out-parameter and reports
// overflow through errno. Safe C++ bans both (taking an address, pointer
// subtraction, errno), and std::stod's size_t* out-parameter has the same
// problem, so this one call is unchecked. It reads only s, which is
// NUL-terminated, and writes only its locals.
template <class T>
__unsafe inline auto strtod_prefix(const std::string &s) -> StrtodResult<T> {
  const char *first = s.c_str();
  char *ptr = nullptr;
  errno = 0;
  T x = generic_strtod<T>(first, &ptr);
  return {x, static_cast<std::size_t>(ptr - first), errno == ERANGE};
}

} // namespace

template <class T> inline auto do_strtod(std::string const &s) -> T {
  if (isspace(static_cast<unsigned char>(s[0])) || s[0] == '+') {
    throw std::invalid_argument{"pattern '" + s + "' not found"};
  }

  const auto r = strtod_prefix<T>(s);
  if (!r.out_of_range) {
    if (r.consumed == s.size()) {
      return r.value;
    }
    throw std::invalid_argument{"pattern '" + s +
                                "' does not match to the end"};
  }
  throw std::range_error{"'" + s + "' not representable"};
}

template <class T> struct parse_number<T, chars_format::general> {
  auto operator()(std::string const &s) -> T {
    if (auto r = consume_hex_prefix(s); r.is_hexadecimal) {
      throw std::invalid_argument{
          "chars_format::general does not parse hexfloat"};
    }
    if (auto r = consume_binary_prefix(s); r.is_binary) {
      throw std::invalid_argument{
          "chars_format::general does not parse binfloat"};
    }

    try {
      return do_strtod<T>(s);
    } catch (const std::invalid_argument &err) {
      throw std::invalid_argument("Failed to parse '" + s +
                                  "' as number: " + err.what());
    } catch (const std::range_error &err) {
      throw std::range_error("Failed to parse '" + s +
                             "' as number: " + err.what());
    }
  }
};

template <class T> struct parse_number<T, chars_format::hex> {
  auto operator()(std::string const &s) -> T {
    if (auto r = consume_hex_prefix(s); !r.is_hexadecimal) {
      throw std::invalid_argument{"chars_format::hex parses hexfloat"};
    }
    if (auto r = consume_binary_prefix(s); r.is_binary) {
      throw std::invalid_argument{"chars_format::hex does not parse binfloat"};
    }

    try {
      return do_strtod<T>(s);
    } catch (const std::invalid_argument &err) {
      throw std::invalid_argument("Failed to parse '" + s +
                                  "' as hexadecimal: " + err.what());
    } catch (const std::range_error &err) {
      throw std::range_error("Failed to parse '" + s +
                             "' as hexadecimal: " + err.what());
    }
  }
};

template <class T> struct parse_number<T, chars_format::binary> {
  auto operator()(std::string const &s) -> T {
    if (auto r = consume_hex_prefix(s); r.is_hexadecimal) {
      throw std::invalid_argument{
          "chars_format::binary does not parse hexfloat"};
    }
    if (auto r = consume_binary_prefix(s); !r.is_binary) {
      throw std::invalid_argument{"chars_format::binary parses binfloat"};
    }

    return do_strtod<T>(s);
  }
};

template <class T> struct parse_number<T, chars_format::scientific> {
  auto operator()(std::string const &s) -> T {
    if (auto r = consume_hex_prefix(s); r.is_hexadecimal) {
      throw std::invalid_argument{
          "chars_format::scientific does not parse hexfloat"};
    }
    if (auto r = consume_binary_prefix(s); r.is_binary) {
      throw std::invalid_argument{
          "chars_format::scientific does not parse binfloat"};
    }
    if (s.find_first_of(std::string_view{"eE"}) == std::string::npos) {
      throw std::invalid_argument{
          "chars_format::scientific requires exponent part"};
    }

    try {
      return do_strtod<T>(s);
    } catch (const std::invalid_argument &err) {
      throw std::invalid_argument("Failed to parse '" + s +
                                  "' as scientific notation: " + err.what());
    } catch (const std::range_error &err) {
      throw std::range_error("Failed to parse '" + s +
                             "' as scientific notation: " + err.what());
    }
  }
};

template <class T> struct parse_number<T, chars_format::fixed> {
  auto operator()(std::string const &s) -> T {
    if (auto r = consume_hex_prefix(s); r.is_hexadecimal) {
      throw std::invalid_argument{
          "chars_format::fixed does not parse hexfloat"};
    }
    if (auto r = consume_binary_prefix(s); r.is_binary) {
      throw std::invalid_argument{
          "chars_format::fixed does not parse binfloat"};
    }
    if (s.find_first_of(std::string_view{"eE"}) != std::string::npos) {
      throw std::invalid_argument{
          "chars_format::fixed does not parse exponent part"};
    }

    try {
      return do_strtod<T>(s);
    } catch (const std::invalid_argument &err) {
      throw std::invalid_argument("Failed to parse '" + s +
                                  "' as fixed notation: " + err.what());
    } catch (const std::range_error &err) {
      throw std::range_error("Failed to parse '" + s +
                             "' as fixed notation: " + err.what());
    }
  }
};

// The text of a string literal up to its first NUL, read within its bound.
template <std::size_t N> std::string from_char_array(const char (&a)[N]) {
  std::string s;
  for (const char c : a) {
    if (c == '\0') {
      break;
    }
    s += c;
  }
  return s;
}

// Takes the container: Safe C++ bans passing a pair of iterators around.
inline std::string join(const std::vector<std::string> &items,
                        const std::string &separator) {
  std::stringstream value;
  bool first = true;
  for (const auto &item : items) {
    if (!first) {
      value << separator;
    }
    value << item;
    first = false;
  }
  return value.str();
}

template <typename T> struct can_invoke_to_string {
  template <typename U>
  static auto test(int)
      -> decltype(std::to_string(std::declval<U>()), std::true_type{});

  template <typename U> static auto test(...) -> std::false_type;

  static constexpr bool value = decltype(test<T>(0))::value;
};

template <typename T> struct IsChoiceTypeSupported {
  using CleanType = typename std::decay<T>::type;
  static const bool value = std::is_integral<CleanType>::value ||
                            std::is_same<CleanType, std::string>::value ||
                            std::is_same<CleanType, std::string_view>::value ||
                            std::is_same<CleanType, const char *>::value;
};

template <typename StringType>
std::size_t get_levenshtein_distance(const StringType &s1,
                                     const StringType &s2) {
  std::vector<std::vector<std::size_t>> dp(
      s1.size() + 1, std::vector<std::size_t>(s2.size() + 1, 0));

  for (std::size_t i = 0; i <= s1.size(); ++i) {
    for (std::size_t j = 0; j <= s2.size(); ++j) {
      if (i == 0) {
        dp[i][j] = j;
      } else if (j == 0) {
        dp[i][j] = i;
      } else if (s1[i - 1] == s2[j - 1]) {
        dp[i][j] = dp[i - 1][j - 1];
      } else {
        dp[i][j] = 1 + std::min<std::size_t>({dp[i - 1][j], dp[i][j - 1], dp[i - 1][j - 1]});
      }
    }
  }

  return dp[s1.size()][s2.size()];
}

template <typename ValueType>
std::string get_most_similar_string(const std::map<std::string, ValueType> &map,
                                    const std::string &input) {
  std::string most_similar{};
  std::size_t min_distance = (std::numeric_limits<std::size_t>::max)();

  for (const auto &entry : map) {
    std::size_t distance = get_levenshtein_distance(entry.first, input);
    if (distance < min_distance) {
      min_distance = distance;
      most_similar = entry.first;
    }
  }

  return most_similar;
}

// RAII guard: forces space-fill and left-justification for help/usage
// rendering, restoring the stream's original flags/fill on scope exit (even
// if a write throws), so printing doesn't leak into or inherit from the
// caller's stream state.
// Safe C++ allows a field holding a reference only in a view class, and a
// view class cannot have a destructor, so the guard holds no stream: it
// takes the stream in its constructor and in restore(), which callers run
// on the way out and when a write throws.
class StreamFormatGuard {
public:
  explicit StreamFormatGuard(std::ostream &stream)
      : m_flags(stream.flags()), m_fill(stream.fill()) {
    stream.setf(std::ios_base::left, std::ios_base::adjustfield);
    stream.fill(' ');
  }

  void restore(std::ostream &stream) const {
    stream.flags(m_flags);
    stream.fill(m_fill);
  }

private:
  std::ios_base::fmtflags m_flags{};
  char m_fill{};
};

// std::any is not on the Safe C++ library list, so this is a small one: a
// value of any copyable type, read back by its exact type. Values never
// change once stored, so copies share them through shared_ptr<const ...>.
class AnyValue {
  struct Base {
    virtual ~Base() = default;
  };
  template <class T> struct Holder final : Base {
    // The {} is never used (the constructor sets value), so T needs no
    // default constructor; Safe C++ wants every field to have one.
    const T value{};
    explicit Holder(T v) : value(std::move(v)) {}
  };
  std::shared_ptr<const Base> _Nullable m_ptr;

public:
  AnyValue() = default;
  template <class T, class D = std::decay_t<T>,
            class = std::enable_if_t<!std::is_same_v<D, AnyValue>>>
  AnyValue(T &&value)
      : m_ptr(std::make_shared<const Holder<D>>(std::forward<T>(value))) {}

  bool has_value() const { return m_ptr != nullptr; }

  // Throws like std::any_cast when the stored type is not T.
  template <class T> T get() const {
    if (const auto *holder = dynamic_cast<const Holder<T> *>(m_ptr.get())) {
      return holder->value;
    }
    throw bad_any_cast();
  }

  // Stands in for std::bad_any_cast, which is not on the library list.
  class bad_any_cast : public std::logic_error {
  public:
    bad_any_cast() : std::logic_error("bad any cast") {}
  };
};

// std::function is not on the Safe C++ library list, so this is a small one:
// a copyable callable taking the argument's text. Valued actions return the
// value to store; void actions return an empty AnyValue.
class Action {
  struct Base {
    virtual ~Base() = default;
    virtual std::unique_ptr<Base> _Nonnull clone() const = 0;
    virtual AnyValue call(const std::string &s) = 0;
  };
  template <class F> struct Impl final : Base {
    F f;
    explicit Impl(F fn) : f(std::move(fn)) {}
    std::unique_ptr<Base> _Nonnull clone() const override {
      return std::make_unique<Impl>(f);
    }
    AnyValue call(const std::string &s) override {
      if constexpr (std::is_void_v<std::invoke_result_t<F &, const std::string &>>) {
        f(s);
        return AnyValue();
      } else {
        return AnyValue(f(s));
      }
    }
  };
  std::unique_ptr<Base> m_impl;
  bool m_is_valued = false;

public:
  template <class F, class = std::enable_if_t<
                         !std::is_same_v<std::decay_t<F>, Action>>>
  explicit Action(F f)
      : m_impl(std::make_unique<Impl<F>>(std::move(f))),
        m_is_valued(!std::is_void_v<
                    std::invoke_result_t<F &, const std::string &>>) {}
  Action(const Action &other)
      : m_impl(other.m_impl->clone()), m_is_valued(other.m_is_valued) {}
  Action(Action &&) = default;
  // Safe C++ bans a hand-written copy assignment, and unique_ptr has none,
  // so an Action is copied only by construction.
  Action &operator=(const Action &) = delete;
  Action &operator=(Action &&) = default;

  bool is_valued() const { return m_is_valued; }
  AnyValue operator()(const std::string &s) { return m_impl->call(s); }
};

} // namespace details

enum class nargs_pattern { optional, any, at_least_one };

enum class default_arguments : unsigned int {
  none = 0,
  help = 1,
  version = 2,
  all = help | version,
};

inline default_arguments operator&(const default_arguments &a,
                                   const default_arguments &b) {
  return static_cast<default_arguments>(
      static_cast<std::underlying_type<default_arguments>::type>(a) &
      static_cast<std::underlying_type<default_arguments>::type>(b));
}

class ArgumentParser;

class Argument {
  friend class ArgumentParser;
  friend auto operator<<(std::ostream &stream, const ArgumentParser &parser)
      -> std::ostream &;

public:
  // Takes the names as strings: std::index_sequence is not on the Safe C++
  // library list.
  explicit Argument(std::string_view prefix_chars,
                    std::vector<std::string> names)
      : m_names(std::move(names)), m_prefix_chars(prefix_chars) {
    for (const auto &name : m_names) {
      if (is_optional(name, prefix_chars)) {
        m_is_optional = true;
      }
    }
    std::ranges::sort(
        m_names, [](const auto &lhs, const auto &rhs) {
          return lhs.size() == rhs.size() ? lhs < rhs : lhs.size() < rhs.size();
        });
  }

  Argument &help(std::string help_text) {
    m_help = std::move(help_text);
    return *this;
  }

  Argument &metavar(std::string metavar) {
    m_metavar = std::move(metavar);
    return *this;
  }

  template <typename T> Argument &default_value(T &&value) {
    m_num_args_range = NArgsRange{0, m_num_args_range.get_max()};
    m_default_value_repr = details::repr(value);

    if constexpr (std::is_convertible_v<T, std::string_view>) {
      m_default_value_str = std::string{std::string_view{value}};
    } else if constexpr (details::can_invoke_to_string<T>::value) {
      m_default_value_str = std::to_string(value);
    }

    m_default_value = std::forward<T>(value);
    return *this;
  }

  // Was default_value(const char *): Safe C++ bans building a string from a
  // raw char pointer, so a string literal is taken as an array and copied by
  // its bound.
  template <std::size_t N> Argument &default_value(const char (&value)[N]) {
    return default_value(details::from_char_array(value));
  }

  Argument &required() {
    m_is_required = true;
    return *this;
  }

  Argument &implicit_value(details::AnyValue value) {
    m_implicit_value = std::move(value);
    m_num_args_range = NArgsRange{0, 0};
    return *this;
  }

  // This is shorthand for:
  //   program.add_argument("foo")
  //     .default_value(false)
  //     .implicit_value(true)
  Argument &flag() {
    default_value(false);
    implicit_value(true);
    return *this;
  }

  template <class F, class... Args>
  auto action(F &&callable, Args &&... bound_args)
      -> std::enable_if_t<std::is_invocable_v<F, Args..., std::string const>,
                          Argument &> {
    if constexpr (sizeof...(Args) == 0) {
      m_actions.push_back(
          details::Action(std::decay_t<F>(std::forward<F>(callable))));
    } else {
      // The bound arguments are copied, as std::make_tuple did.
      m_actions.push_back(details::Action(
          [f = std::decay_t<F>(std::forward<F>(callable)),
           ... args = std::decay_t<Args>(std::forward<Args>(bound_args))](
              std::string const &opt) mutable {
            // A plain call: std::invoke (which takes member pointers too) is not
            // on the Safe C++ library list.
            return f(args..., opt);
          }));
    }
    return *this;
  }

  // store_into(T &var) is gone: it kept a reference to the caller's variable
  // in an action inside the parser, which Safe C++ rejects (the variable can
  // die before parse_args writes to it). Read the value with get<T>() or
  // present<T>() after parsing instead.

  auto &append() {
    m_is_repeatable = true;
    return *this;
  }

  // Cause the argument to be invisible in usage and help
  auto &hidden() {
    m_is_hidden = true;
    return *this;
  }

  template <char Shape, typename T>
  auto scan() -> std::enable_if_t<std::is_arithmetic_v<T>, Argument &> {
    static_assert(!(std::is_const_v<T> || std::is_volatile_v<T>),
                  "T should not be cv-qualified");
    auto is_one_of = [](char c, auto... x) constexpr {
      return ((c == x) || ...);
    };

    if constexpr (is_one_of(Shape, 'd') && details::standard_integer<T>) {
      action(details::parse_number<T, details::radix_10>());
    } else if constexpr (is_one_of(Shape, 'i') &&
                         details::standard_integer<T>) {
      action(details::parse_number<T>());
    } else if constexpr (is_one_of(Shape, 'u') &&
                         details::standard_unsigned_integer<T>) {
      action(details::parse_number<T, details::radix_10>());
    } else if constexpr (is_one_of(Shape, 'b') &&
                         details::standard_unsigned_integer<T>) {
      action(details::parse_number<T, details::radix_2>());
    } else if constexpr (is_one_of(Shape, 'o') &&
                         details::standard_unsigned_integer<T>) {
      action(details::parse_number<T, details::radix_8>());
    } else if constexpr (is_one_of(Shape, 'x', 'X') &&
                         details::standard_unsigned_integer<T>) {
      action(details::parse_number<T, details::radix_16>());
    } else if constexpr (is_one_of(Shape, 'a', 'A') &&
                         std::is_floating_point_v<T>) {
      action(details::parse_number<T, details::chars_format::hex>());
    } else if constexpr (is_one_of(Shape, 'e', 'E') &&
                         std::is_floating_point_v<T>) {
      action(details::parse_number<T, details::chars_format::scientific>());
    } else if constexpr (is_one_of(Shape, 'f', 'F') &&
                         std::is_floating_point_v<T>) {
      action(details::parse_number<T, details::chars_format::fixed>());
    } else if constexpr (is_one_of(Shape, 'g', 'G') &&
                         std::is_floating_point_v<T>) {
      action(details::parse_number<T, details::chars_format::general>());
    } else {
      static_assert(alignof(T) == 0, "No scan specification for T");
    }

    return *this;
  }

  Argument &nargs(std::size_t num_args) {
    m_num_args_range = NArgsRange{num_args, num_args};
    return *this;
  }

  Argument &nargs(std::size_t num_args_min, std::size_t num_args_max) {
    m_num_args_range = NArgsRange{num_args_min, num_args_max};
    return *this;
  }

  Argument &nargs(nargs_pattern pattern) {
    switch (pattern) {
    case nargs_pattern::optional:
      m_num_args_range = NArgsRange{0, 1};
      break;
    case nargs_pattern::any:
      m_num_args_range =
          NArgsRange{0, (std::numeric_limits<std::size_t>::max)()};
      break;
    case nargs_pattern::at_least_one:
      m_num_args_range =
          NArgsRange{1, (std::numeric_limits<std::size_t>::max)()};
      break;
    }
    return *this;
  }

  Argument &remaining() {
    m_accepts_optional_like_value = true;
    return nargs(nargs_pattern::any);
  }

  template <typename T> void add_choice(T &&choice) {
    static_assert(details::IsChoiceTypeSupported<T>::value,
                  "Only string or integer type supported for choice");
    static_assert(std::is_convertible_v<T, std::string_view> ||
                      details::can_invoke_to_string<T>::value,
                  "Choice is not convertible to string_type");
    if (!m_choices.has_value()) {
      m_choices = std::vector<std::string>{};
    }

    if constexpr (std::is_array_v<std::remove_reference_t<T>>) {
      // A string literal: copied by its bound, since Safe C++ bans building
      // a string from a raw char pointer.
      m_choices.value().push_back(details::from_char_array(choice));
    } else if constexpr (std::is_convertible_v<T, std::string_view>) {
      m_choices.value().push_back(
          std::string{std::string_view{std::forward<T>(choice)}});
    } else if constexpr (details::can_invoke_to_string<T>::value) {
      m_choices.value().push_back(std::to_string(std::forward<T>(choice)));
    }
  }

  Argument &choices() {
    if (!m_choices.has_value()) {
      throw std::runtime_error("Zero choices provided");
    }
    return *this;
  }

  template <typename T, typename... U>
  Argument &choices(T &&first, U &&... rest) {
    add_choice(std::forward<T>(first));
    choices(std::forward<U>(rest)...);
    return *this;
  }

  void find_default_value_in_choices_or_throw() const {

    const auto &choices = m_choices.value();

    if (m_default_value.has_value()) {
      if (std::find(choices.begin(), choices.end(), m_default_value_str) ==
          choices.end()) {
        // provided arg not in list of allowed choices
        // report error

        std::string choices_as_csv =
            std::accumulate(choices.begin(), choices.end(), std::string(),
                            [](const std::string &a, const std::string &b) {
                              return a + (a.empty() ? "" : ", ") + b;
                            });

        throw std::runtime_error(
            std::string{"Invalid default value "} + m_default_value_repr +
            " - allowed options: {" + choices_as_csv + "}");
      }
    }
  }

  bool is_value_in_choices(const std::string &option) const {

    const auto &choices = m_choices.value();

    return (std::find(choices.begin(), choices.end(), option) !=
            choices.end());
  }

  void throw_invalid_arguments_error(const std::string &option) const {
    const auto &choices = m_choices.value();
    const std::string choices_as_csv = std::accumulate(
        choices.begin(), choices.end(), std::string(),
        [](const std::string &option_a, const std::string &option_b) {
          return option_a + (option_a.empty() ? "" : ", ") + option_b;
        });

    throw std::runtime_error(std::string{"Invalid argument "} +
                             details::repr(option) +
                             " - allowed options: {" + choices_as_csv + "}");
  }

  /* The dry_run parameter can be set to true to avoid running the actions,
   * and setting m_is_used. This may be used by a pre-processing step to do
   * a first iteration over arguments.
   *
   * The force_positional parameter indicates that the values in [start, end)
   * appeared after a "--" separator, and so must be treated as positional
   * values even if they look like optional arguments, e.g., "-5" or "--foo".
   */
  // Takes the argument list and indexes into it: Safe C++ bans passing
  // iterator ranges around, and a range whose ends could come from different
  // containers.
  std::size_t consume(const std::vector<std::string> &args, std::size_t start,
                      std::size_t end, std::string used_name = {},
                      bool dry_run = false, bool force_positional = false) {
    if (!m_is_repeatable && m_is_used && !dry_run) {
      // Re-specifying a non-repeatable argument replaces its previous
      // value(s) instead of erroring, matching most CLI parsers' "last
      // occurrence wins" convention.
      m_values.clear();
    }
    m_used_name = std::move(used_name);

    std::size_t passed_options = 0;

    if (m_choices.has_value()) {
      // Check each value in (start, end) and make sure
      // it is in the list of allowed choices/options
      const auto max_number_of_args = m_num_args_range.get_max();
      const auto min_number_of_args = m_num_args_range.get_min();
      for (auto i = start; i != end; ++i) {
        if (is_value_in_choices(args.at(i))) {
          passed_options += 1;
          continue;
        }

        if ((passed_options >= min_number_of_args) &&
            (passed_options <= max_number_of_args)) {
          break;
        }

        throw_invalid_arguments_error(args.at(i));
      }
    }

    const auto num_args_max =
        (m_choices.has_value()) ? passed_options : m_num_args_range.get_max();
    const auto num_args_min = m_num_args_range.get_min();
    std::size_t dist = 0;
    if (num_args_max == 0) {
      if (!dry_run) {
        m_values.push_back(m_implicit_value);
        for (auto &action : m_actions) {
          action({});
        }
        m_is_used = true;
      }
      return start;
    }
    if ((dist = end - start) >= num_args_min) {
      if (num_args_max < dist) {
        end = start + num_args_max;
      }
      if (!m_accepts_optional_like_value && !force_positional) {
        std::size_t stop = start;
        while (stop != end && !is_optional(args.at(stop), m_prefix_chars)) {
          ++stop;
        }
        end = stop;
        dist = end - start;
        if (dist < num_args_min) {
          throw std::runtime_error("Too few arguments for '" +
                                   std::string(m_used_name) + "'.");
        }
      }
      if (!dry_run) {
        for (std::size_t k = 0; k < m_actions.size(); ++k) {
          if (m_actions.at(k).is_valued()) {
            for (auto i = start; i != end; ++i) {
              auto value = m_actions.at(k)(args.at(i));
              m_values.push_back(std::move(value));
            }
          } else {
            for (auto i = start; i != end; ++i) {
              m_actions.at(k)(args.at(i));
            }
            if (!m_default_value.has_value() &&
                !m_accepts_optional_like_value) {
              m_values.resize(end - start);
            }
          }
        }
        if (m_actions.empty()) {
          // The default action stores each value as a string.
          for (auto i = start; i != end; ++i) {
            m_values.emplace_back(args.at(i));
          }
        }
        m_is_used = true;
      }
      return end;
    }
    if (m_default_value.has_value()) {
      if (!dry_run) {
        m_is_used = true;
      }
      return start;
    }
    throw std::runtime_error("Too few arguments for '" +
                             std::string(m_used_name) + "'.");
  }

  /*
   * @throws std::runtime_error if argument values are not valid
   */
  void validate() const {
    if (m_is_optional) {
      // TODO: check if an implicit value was programmed for this argument
      if (!m_is_used && !m_default_value.has_value() && m_is_required) {
        throw_required_arg_not_used_error();
      }
      if (m_is_used && m_is_required && m_values.empty()) {
        throw_required_arg_no_value_provided_error();
      }
    } else {
      if (!m_num_args_range.contains(m_values.size()) &&
          !m_default_value.has_value()) {
        throw_nargs_range_validation_error();
      }
    }

    if (m_choices.has_value()) {
      // Make sure the default value (if provided)
      // is in the list of choices
      find_default_value_in_choices_or_throw();
    }
  }

  std::string get_names_csv(char separator = ',') const {
    std::string result;
    for (const auto &name : m_names) {
      result = result.empty() ? name : result + separator + name;
    }
    return result;
  }

  std::string get_usage_full() const {
    std::stringstream usage;

    usage << get_names_csv('/');
    const std::string metavar = !m_metavar.empty() ? m_metavar : "VAR";
    if (m_num_args_range.get_max() > 0) {
      usage << " " << metavar;
      if (m_num_args_range.get_max() > 1) {
        usage << "...";
      }
    }
    return usage.str();
  }

  std::string get_inline_usage() const {
    std::stringstream usage;
    // Find the longest variant to show in the usage string
    std::string longest_name = m_names.front();
    for (const auto &s : m_names) {
      if (s.size() > longest_name.size()) {
        longest_name = s;
      }
    }
    if (!m_is_required) {
      usage << "[";
    }
    usage << longest_name;
    const std::string metavar = !m_metavar.empty() ? m_metavar : "VAR";
    if (m_num_args_range.get_max() > 0) {
      usage << " " << metavar;
      if (m_num_args_range.get_max() > 1 &&
          m_metavar.find(std::string_view{"> <"}) == std::string::npos) {
        usage << "...";
      }
    }
    if (!m_is_required) {
      usage << "]";
    }
    if (m_is_repeatable) {
      usage << "...";
    }
    return usage.str();
  }

  std::size_t get_arguments_length() const {

    std::size_t names_size = 0;
    for (const auto &s : m_names) {
      names_size += s.size();
    }

    if (is_positional(m_names.front(), m_prefix_chars)) {
      // A set metavar means this replaces the names
      if (!m_metavar.empty()) {
        // Indent and metavar
        return 2 + m_metavar.size();
      }

      // Indent and space-separated
      return 2 + names_size + (m_names.size() - 1);
    }
    // Is an option - include both names _and_ metavar
    // size = text + (", " between names)
    std::size_t size = names_size + 2 * (m_names.size() - 1);
    if (!m_metavar.empty() && m_num_args_range == NArgsRange{1, 1}) {
      size += m_metavar.size() + 1;
    }
    return size + 2; // indent
  }

  friend std::ostream &operator<<(std::ostream &stream,
                                  const Argument &argument) {
    details::StreamFormatGuard format_guard(stream);
    try {
      write_help(stream, argument);
    } catch (...) {
      format_guard.restore(stream);
      throw;
    }
    format_guard.restore(stream);
    return stream;
  }

  static void write_help(std::ostream &stream, const Argument &argument) {
    std::stringstream name_stream;
    name_stream << "  "; // indent
    if (argument.is_positional(argument.m_names.front(),
                               argument.m_prefix_chars)) {
      if (!argument.m_metavar.empty()) {
        name_stream << argument.m_metavar;
      } else {
        name_stream << details::join(argument.m_names, " ");
      }
    } else {
      name_stream << details::join(argument.m_names, ", ");
      // If we have a metavar, and one narg - print the metavar
      if (!argument.m_metavar.empty() &&
          argument.m_num_args_range == NArgsRange{1, 1}) {
        name_stream << " " << argument.m_metavar;
      }
      else if (!argument.m_metavar.empty() &&
               argument.m_num_args_range.get_min() == argument.m_num_args_range.get_max() &&
               argument.m_metavar.find(std::string_view{"> <"}) != std::string::npos) {
        name_stream << " " << argument.m_metavar;
      }
    }

    // align multiline help message
    auto stream_width = stream.width();
    auto name_padding = std::string(name_stream.str().size(), ' ');
    auto pos = std::string::size_type{};
    auto prev = std::string::size_type{};
    auto first_line = true;
    const std::string hspace = "  "; // minimal space between name and help message
    stream << name_stream.str();
    std::string_view help_view(argument.m_help);
    while ((pos = argument.m_help.find('\n', prev)) != std::string::npos) {
      auto line = help_view.substr(prev, pos - prev + 1);
      if (first_line) {
        stream << hspace << line;
        first_line = false;
      } else {
        stream.width(stream_width);
        stream << name_padding << hspace << line;
      }
      prev += pos - prev + 1;
    }
    if (first_line) {
      stream << hspace << argument.m_help;
    } else {
      auto leftover = help_view.substr(prev, argument.m_help.size() - prev);
      if (!leftover.empty()) {
        stream.width(stream_width);
        stream << name_padding << hspace << leftover;
      }
    }

    // print nargs spec
    if (!argument.m_help.empty()) {
      stream << " ";
    }
    stream << argument.m_num_args_range;

    bool add_space = false;
    if (argument.m_default_value.has_value() &&
        argument.m_num_args_range != NArgsRange{0, 0}) {
      stream << "[default: " << argument.m_default_value_repr << "]";
      add_space = true;
    } else if (argument.m_is_required) {
      stream << "[required]";
      add_space = true;
    }
    if (argument.m_is_repeatable) {
      if (add_space) {
        stream << " ";
      }
      stream << "[may be repeated]";
    }
    stream << "\n";
  }

  template <typename T> bool operator!=(const T &rhs) const {
    return !(*this == rhs);
  }

  /*
   * Compare to an argument value of known type
   * @throws std::logic_error in case of incompatible types
   */
  template <typename T> bool operator==(const T &rhs) const {
    // For a container, get<T>() already unpacked each element, so the
    // container's own == compares sizes and elements as std::equal did.
    return get<T>() == rhs;
  }

  // Whether this argument was supplied on the command line.
  bool is_used() const { return m_is_used; }

  explicit operator bool() const { return is_used(); }

  /*
   * positional:
   *    _empty_
   *    '-'
   *    '-' decimal-literal
   *    !'-' anything
   */
  static bool is_positional(std::string_view name,
                            std::string_view prefix_chars) {
    auto first = lookahead(name);

    if (first == eof) {
      return true;
    }
    if (prefix_chars.find(static_cast<char>(first)) !=
                          std::string_view::npos) {
      name.remove_prefix(1);
      if (name.empty()) {
        return true;
      }
      return is_decimal_literal(name);
    }
    return true;
  }

private:
  class NArgsRange {
    std::size_t m_min = 0;
    std::size_t m_max = 0;

  public:
    NArgsRange(std::size_t minimum, std::size_t maximum)
        : m_min(minimum), m_max(maximum) {
      if (minimum > maximum) {
        throw std::logic_error("Range of number of arguments is invalid");
      }
    }

    bool contains(std::size_t value) const {
      return value >= m_min && value <= m_max;
    }

    bool is_exact() const { return m_min == m_max; }

    bool is_right_bounded() const {
      return m_max < (std::numeric_limits<std::size_t>::max)();
    }

    std::size_t get_min() const { return m_min; }

    std::size_t get_max() const { return m_max; }

    // Print help message
    friend auto operator<<(std::ostream &stream, const NArgsRange &range)
        -> std::ostream & {
      if (range.m_min == range.m_max) {
        if (range.m_min != 0 && range.m_min != 1) {
          stream << "[nargs: " << range.m_min << "] ";
        }
      } else {
        if (range.m_max == (std::numeric_limits<std::size_t>::max)()) {
          stream << "[nargs: " << range.m_min << " or more] ";
        } else {
          stream << "[nargs=" << range.m_min << ".." << range.m_max << "] ";
        }
      }
      return stream;
    }

    bool operator==(const NArgsRange &rhs) const {
      return rhs.m_min == m_min && rhs.m_max == m_max;
    }

    bool operator!=(const NArgsRange &rhs) const { return !(*this == rhs); }
  };

  void throw_nargs_range_validation_error() const {
    std::stringstream stream;
    if (!m_used_name.empty()) {
      stream << m_used_name << ": ";
    } else {
      stream << m_names.front() << ": ";
    }
    if (m_num_args_range.is_exact()) {
      stream << m_num_args_range.get_min();
    } else if (m_num_args_range.is_right_bounded()) {
      stream << m_num_args_range.get_min() << " to "
             << m_num_args_range.get_max();
    } else {
      stream << m_num_args_range.get_min() << " or more";
    }
    stream << " argument(s) expected. " << m_values.size() << " provided.";
    throw std::runtime_error(stream.str());
  }

  void throw_required_arg_not_used_error() const {
    std::stringstream stream;
    stream << m_names.front() << ": required.";
    throw std::runtime_error(stream.str());
  }

  void throw_required_arg_no_value_provided_error() const {
    std::stringstream stream;
    stream << m_used_name << ": no value provided.";
    throw std::runtime_error(stream.str());
  }

  static constexpr int eof = std::char_traits<char>::eof();

  static auto lookahead(std::string_view s) -> int {
    if (s.empty()) {
      return eof;
    }
    return static_cast<int>(static_cast<unsigned char>(s[0]));
  }

  /*
   * decimal-literal:
   *    '0'
   *    nonzero-digit digit-sequence_opt
   *    integer-part fractional-part
   *    fractional-part
   *    integer-part '.' exponent-part_opt
   *    integer-part exponent-part
   *
   * integer-part:
   *    digit-sequence
   *
   * fractional-part:
   *    '.' post-decimal-point
   *
   * post-decimal-point:
   *    digit-sequence exponent-part_opt
   *
   * exponent-part:
   *    'e' post-e
   *    'E' post-e
   *
   * post-e:
   *    sign_opt digit-sequence
   *
   * sign: one of
   *    '+' '-'
   */
  static bool is_decimal_literal(std::string_view s) {
    auto is_digit = [](auto c) constexpr {
      switch (c) {
      case '0':
      case '1':
      case '2':
      case '3':
      case '4':
      case '5':
      case '6':
      case '7':
      case '8':
      case '9':
        return true;
      default:
        return false;
      }
    };

    // precondition: we have consumed or will consume at least one digit
    auto consume_digits = [=](std::string_view sd) {
      std::size_t i = 0;
      while (i < sd.size() && is_digit(sd[i])) {
        ++i;
      }
      return sd.substr(i);
    };

    // Safe C++ bans goto, so each label of the grammar below became a lambda
    // that the label's gotos now call.
    auto post_e = [=](std::string_view t) {
      switch (lookahead(t)) {
      case '-':
      case '+':
        t.remove_prefix(1);
      }
      if (is_digit(lookahead(t))) {
        t = consume_digits(t);
        return t.empty();
      }
      return false;
    };

    auto exponent_part_opt = [=](std::string_view t) {
      switch (lookahead(t)) {
      case eof:
        return true;
      case 'e':
      case 'E': {
        t.remove_prefix(1);
        return post_e(t);
      }
      default:
        return false;
      }
    };

    auto post_decimal_point = [=](std::string_view t) {
      if (is_digit(lookahead(t))) {
        return exponent_part_opt(consume_digits(t));
      }
      return false;
    };

    auto integer_part_consumed = [=](std::string_view t) {
      switch (lookahead(t)) {
      case '.': {
        t.remove_prefix(1);
        if (is_digit(lookahead(t))) {
          return post_decimal_point(t);
        } else {
          return exponent_part_opt(t);
        }
      }
      case 'e':
      case 'E': {
        t.remove_prefix(1);
        return post_e(t);
      }
      default:
        return false;
      }
    };

    switch (lookahead(s)) {
    case '0': {
      s.remove_prefix(1);
      if (s.empty()) {
        return true;
      }
      return integer_part_consumed(consume_digits(s));
    }
    case '1':
    case '2':
    case '3':
    case '4':
    case '5':
    case '6':
    case '7':
    case '8':
    case '9': {
      s = consume_digits(s);
      if (s.empty()) {
        return true;
      }
      return integer_part_consumed(s);
    }
    case '.': {
      s.remove_prefix(1);
      return post_decimal_point(s);
    }
    default:
      return false;
    }
  }

  static bool is_optional(std::string_view name,
                          std::string_view prefix_chars) {
    return !is_positional(name, prefix_chars);
  }

  /*
   * Get argument value given a type
   * @throws std::logic_error in case of incompatible types
   */
  template <typename T> T get() const {
    if (!m_values.empty()) {
      if constexpr (details::IsContainer<T>) {
        return any_cast_container<T>(m_values);
      } else {
        return m_values.front().get<T>();
      }
    }
    if (m_default_value.has_value()) {
      return m_default_value.get<T>();
    }
    if constexpr (details::IsContainer<T>) {
      if (!m_accepts_optional_like_value) {
        return any_cast_container<T>(m_values);
      }
    }

    throw std::logic_error("No value provided for '" + m_names.back() + "'.");
  }

  /*
   * Get argument value given a type.
   * @pre The object has no default value.
   * @returns The stored value if any, std::nullopt otherwise.
   */
  template <typename T> auto present() const -> std::optional<T> {
    if (m_default_value.has_value()) {
      throw std::logic_error("Argument with default value always presents");
    }
    if (m_values.empty()) {
      return std::nullopt;
    }
    if constexpr (details::IsContainer<T>) {
      return any_cast_container<T>(m_values);
    } else {
      return m_values.front().get<T>();
    }
  }

  template <typename T>
  static auto any_cast_container(const std::vector<details::AnyValue> &operand)
      -> T {
    using ValueType = typename T::value_type;

    T result;
    for (const auto &value : operand) {
      result.insert(result.end(), value.get<ValueType>());
    }
    return result;
  }

  void set_usage_newline_counter(int i) { m_usage_newline_counter = i; }

  void set_group_idx(std::size_t i) { m_group_idx = i; }

  // The help and version arguments: their actions need the parser, which an
  // action cannot keep a reference to under Safe C++, so the parser runs them.
  enum class Builtin { none, help, version };

  std::vector<std::string> m_names;
  std::string m_used_name;
  std::string m_help;
  std::string m_metavar;
  details::AnyValue m_default_value;
  std::string m_default_value_repr;
  std::optional<std::string>
      m_default_value_str; // used for checking default_value against choices
  details::AnyValue m_implicit_value;
  std::optional<std::vector<std::string>> m_choices{std::nullopt};
  // With no actions, each value is stored as a string.
  std::vector<details::Action> m_actions;
  std::vector<details::AnyValue> m_values;
  NArgsRange m_num_args_range{1, 1};
  // Safe C++ requires every field to have a default value, which a bit-field
  // can only have from C++20 on, so these are plain bools.
  bool m_accepts_optional_like_value = false;
  bool m_is_optional = false;
  bool m_is_required = false;
  bool m_is_repeatable = false;
  bool m_is_used = false;
  bool m_is_hidden = false;   // if set, does not appear in usage or help
  // A copy of the parser's prefix_chars: a view of it would dangle if the
  // parser's string changed.
  std::string m_prefix_chars;
  int m_usage_newline_counter = 0;
  std::size_t m_group_idx = 0;
  Builtin m_builtin = Builtin::none;
};

namespace details {
// std::exit is not on the Safe C++ library list (it runs static destructors
// while other threads may still be using those objects). The help and
// version arguments exit the way upstream argparse does, so this one call
// is unchecked.
__unsafe inline void exit_process(int code) { std::exit(code); }
} // namespace details

class ArgumentParser {
public:
  // The std::ostream &os parameter is gone: the help and version actions kept
  // a reference to it inside the parser, which Safe C++ rejects. They print
  // to stdout with std::printf, since Safe C++ bans the global std::cout.
  explicit ArgumentParser(std::string program_name = {},
                          std::string version = "1.0",
                          default_arguments add_args = default_arguments::all,
                          bool exit_on_default_arguments = true)
      : m_program_name(std::move(program_name)), m_version(std::move(version)),
        m_exit_on_default_arguments(exit_on_default_arguments),
        m_parser_path(m_program_name) {
    if ((add_args & default_arguments::help) == default_arguments::help) {
      add_argument("-h", "--help")
          .default_value(false)
          .help("shows help message and exits")
          .implicit_value(true)
          .nargs(0)
          .m_builtin = Argument::Builtin::help;
    }
    if ((add_args & default_arguments::version) == default_arguments::version) {
      add_argument("-v", "--version")
          .default_value(false)
          .help("prints version information and exits")
          .implicit_value(true)
          .nargs(0)
          .m_builtin = Argument::Builtin::version;
    }
  }

  ~ArgumentParser() = default;

  // Upstream deletes copy and move: it kept list iterators and references
  // into itself. This port keeps indices instead, so a parser can be copied
  // and moved, and a parent owns copies of its subparsers.

  explicit operator bool() const {
    auto arg_used = false;
    for (const auto &[name, ref] : m_argument_map) {
      if (argument_at(ref).m_is_used) {
        arg_used = true;
      }
    }
    auto subparser_used = false;
    for (const auto &[name, used] : m_subparser_used) {
      if (used) {
        subparser_used = true;
      }
    }

    return m_is_parsed && (arg_used || subparser_used);
  }

  // Was a variadic template taking const char * names. Safe C++ bans building
  // a string from a raw char pointer, so the names are string_views, made at
  // the call site, where a string literal is allowed.
  Argument &add_argument(std::string_view a) {
    return add_argument_names({std::string(a)});
  }
  Argument &add_argument(std::string_view a, std::string_view b) {
    return add_argument_names({std::string(a), std::string(b)});
  }
  Argument &add_argument(std::string_view a, std::string_view b,
                         std::string_view c) {
    return add_argument_names({std::string(a), std::string(b), std::string(c)});
  }
  Argument &add_argument(std::string_view a, std::string_view b,
                         std::string_view c, std::string_view d) {
    return add_argument_names(
        {std::string(a), std::string(b), std::string(c), std::string(d)});
  }

  // Was a class holding a reference to the parser and pointers to its
  // arguments, returned by reference from a vector that the next group
  // reallocates. Now it is a view class returned by value: it borrows the
  // parser, and the checker keeps it from outliving the parser.
  class [[gsl::Pointer]] MutuallyExclusiveGroup {
    friend class ArgumentParser;

  public:
    MutuallyExclusiveGroup() = delete;

    explicit MutuallyExclusiveGroup(ArgumentParser &parent,
                                    std::size_t index)
        : m_parent(parent), m_index(index) {}

    Argument &add_argument(std::string_view a) {
      return add_names({std::string(a)});
    }
    Argument &add_argument(std::string_view a, std::string_view b) {
      return add_names({std::string(a), std::string(b)});
    }
    Argument &add_argument(std::string_view a, std::string_view b,
                           std::string_view c) {
      return add_names({std::string(a), std::string(b), std::string(c)});
    }

  private:
    Argument &add_names(std::vector<std::string> names) {
      const ArgumentRef ref = m_parent.add_argument_ref(std::move(names));
      m_parent.m_mutually_exclusive_groups.at(m_index).m_elements.push_back(
          ref);
      return m_parent.argument_at(ref);
    }

    ArgumentParser &m_parent;
    std::size_t m_index = 0;
  };

  MutuallyExclusiveGroup add_mutually_exclusive_group(bool required = false) {
    MutexGroupData group;
    group.m_required = required;
    m_mutually_exclusive_groups.push_back(std::move(group));
    return MutuallyExclusiveGroup(*this, m_mutually_exclusive_groups.size() - 1);
  }

  // Parameter packed add_parents method
  // Accepts a variadic number of ArgumentParser objects
  template <typename... Targs>
  ArgumentParser &add_parents(const Targs &... f_args) {
    // std::ref is not on the Safe C++ library list: a fold expression
    // visits each parent instead.
    (add_parent(f_args), ...);
    return *this;
  }

  // Ask for the next optional arguments to be displayed on a separate
  // line in usage() output. Only effective if set_usage_max_line_width() is
  // also used.
  ArgumentParser &add_usage_newline() {
    ++m_usage_newline_counter;
    return *this;
  }

  // Ask for the next optional arguments to be displayed in a separate section
  // in usage() and help (<< *this) output.
  // For usage(), this is only effective if set_usage_max_line_width() is
  // also used.
  ArgumentParser &add_group(std::string group_name) {
    m_group_names.emplace_back(std::move(group_name));
    return *this;
  }

  ArgumentParser &add_description(std::string description) {
    m_description = std::move(description);
    return *this;
  }

  ArgumentParser &add_epilog(std::string epilog) {
    m_epilog = std::move(epilog);
    return *this;
  }

  // Add a un-documented/hidden alias for an argument.
  // Was add_hidden_alias_for(Argument &arg, ...), which found the argument by
  // its address; Safe C++ bans taking an address, and a reference into this
  // parser passed alongside the parser itself overlaps it. The argument is
  // named by one of its names instead.
  ArgumentParser &add_hidden_alias_for(std::string_view arg_name,
                                       std::string_view alias) {
    const auto name = std::string(arg_name);
    if (m_argument_map.contains(name) &&
        !m_argument_map.at(name).m_positional) {
      const ArgumentRef ref = m_argument_map.at(name);
      m_argument_map.insert_or_assign(std::string(alias), ref);
      return *this;
    }
    throw std::logic_error(
        "Argument is not an optional argument of this parser");
  }

  // Upstream's form, kept for plain C++ callers. It finds the argument by
  // its first name, not its address. Safe C++ code cannot call it with an
  // argument of this parser (the two overlap), so it uses the name form.
  ArgumentParser &add_hidden_alias_for(const Argument &arg,
                                       std::string_view alias) {
    const std::string name = arg.m_names.front();
    return add_hidden_alias_for(std::string_view(name), alias);
  }

  /* Getter for arguments and subparsers.
   * @throws std::logic_error in case of an invalid argument or subparser name
   */
  template <typename T = Argument> T &at(std::string_view name) {
    if constexpr (std::is_same_v<T, Argument>) {
      return (*this)[name];
    } else {
      std::string str_name(name);
      if (m_subparser_map.contains(str_name)) {
        return m_subparsers.at(m_subparser_map.at(str_name));
      }
      throw std::logic_error("No such subparser: " + str_name);
    }
  }

  ArgumentParser &set_prefix_chars(std::string prefix_chars) {
    m_prefix_chars = std::move(prefix_chars);
    return *this;
  }

  ArgumentParser &set_assign_chars(std::string assign_chars) {
    m_assign_chars = std::move(assign_chars);
    return *this;
  }

  /* Call parse_args_internal - which does all the work
   * Then, validate the parsed arguments
   * This variant is used mainly for testing
   * @throws std::runtime_error in case of any invalid argument
   */
  void parse_args(const std::vector<std::string> &arguments) {
    parse_args_internal(arguments);
    validate_parsed_arguments();
  }

  /* Call parse_known_args_internal - which does all the work
   * Then, validate the parsed arguments
   * This variant is used mainly for testing
   * @throws std::runtime_error in case of any invalid argument
   */
  std::vector<std::string>
  parse_known_args(const std::vector<std::string> &arguments) {
    auto unknown_arguments = parse_known_args_internal(arguments);
    validate_parsed_arguments();
    return unknown_arguments;
  }

  /* Main entry point for parsing command-line arguments using this
   * ArgumentParser
   * @throws std::runtime_error in case of any invalid argument
   */
  // Safe C++: argv is a raw array of C strings, read by index and strlen.
  // NOLINTNEXTLINE(cppcoreguidelines-avoid-c-arrays)
  __unsafe void parse_args(int argc, const char *const argv[]) {
    parse_args({argv, argv + argc});
  }

  /* Main entry point for parsing command-line arguments using this
   * ArgumentParser
   * @throws std::runtime_error in case of any invalid argument
   */
  // Safe C++: argv is a raw array of C strings, read by index and strlen.
  // NOLINTNEXTLINE(cppcoreguidelines-avoid-c-arrays)
  __unsafe auto parse_known_args(int argc, const char *const argv[]) {
    return parse_known_args({argv, argv + argc});
  }

  /* Getter for options with default values.
   * @throws std::logic_error if parse_args() has not been previously called
   * @throws std::logic_error if there is no such option
   * @throws std::logic_error if the option has no value
   * @throws AnyValue::bad_any_cast if the option is not of type T
   */
  template <typename T = std::string> T get(std::string_view arg_name) const {
    if (!m_is_parsed) {
      throw std::logic_error("Nothing parsed, no arguments are available.");
    }
    return (*this)[arg_name].get<T>();
  }

  /* Getter for options without default values.
   * @pre The option has no default value.
   * @throws std::logic_error if there is no such option
   * @throws AnyValue::bad_any_cast if the option is not of type T
   */
  template <typename T = std::string>
  auto present(std::string_view arg_name) const -> std::optional<T> {
    return (*this)[arg_name].present<T>();
  }

  /* Getter that returns true for user-supplied options. Returns false if not
   * user-supplied, even with a default value.
   */
  auto is_used(std::string_view arg_name) const {
    return (*this)[arg_name].is_used();
  }

  /* Getter that returns true if a subcommand is used.
   */
  auto is_subcommand_used(std::string_view subcommand_name) const {
    return m_subparser_used.at(std::string(subcommand_name));
  }

  /* Getter that returns true if a subcommand is used.
   */
  auto is_subcommand_used(const ArgumentParser &subparser) const {
    return is_subcommand_used(subparser.m_program_name);
  }

  /* Indexing operator. Return a reference to an Argument object
   * Used in conjunction with Argument.operator== e.g., parser["foo"] == true
   * @throws std::logic_error in case of an invalid argument name
   */
  // Upstream's const operator[] handed out a non-const Argument through a
  // list iterator; here a const parser gives a const Argument.
  const Argument &operator[](std::string_view arg_name) const {
    return argument_at(find_argument(arg_name));
  }
  Argument &operator[](std::string_view arg_name) {
    return argument_at(find_argument(arg_name));
  }

  // Print help message
  friend auto operator<<(std::ostream &stream, const ArgumentParser &parser)
      -> std::ostream & {
    details::StreamFormatGuard format_guard(stream);
    try {
      write_help(stream, parser);
    } catch (...) {
      format_guard.restore(stream);
      throw;
    }
    format_guard.restore(stream);
    return stream;
  }

  static void write_help(std::ostream &stream, const ArgumentParser &parser) {
    auto longest_arg_length = parser.get_length_of_longest_argument();

    stream << parser.usage() << "\n\n";

    if (!parser.m_description.empty()) {
      stream << parser.m_description << "\n\n";
    }

    const bool has_visible_positional_args = std::ranges::any_of(
      parser.m_positional_arguments,
      [](const auto &argument) {
      return !argument.m_is_hidden; });
    if (has_visible_positional_args) {
      stream << "Positional arguments:\n";
    }

    for (const auto &argument : parser.m_positional_arguments) {
      if (!argument.m_is_hidden) {
        stream.width(static_cast<std::streamsize>(longest_arg_length));
        stream << argument;
      }
    }

    if (!parser.m_optional_arguments.empty()) {
      stream << (!has_visible_positional_args ? "" : "\n")
             << "Optional arguments:\n";
    }

    for (const auto &argument : parser.m_optional_arguments) {
      if (argument.m_group_idx == 0 && !argument.m_is_hidden) {
        stream.width(static_cast<std::streamsize>(longest_arg_length));
        stream << argument;
      }
    }

    for (size_t i_group = 0; i_group < parser.m_group_names.size(); ++i_group) {
      stream << "\n" << parser.m_group_names[i_group] << " (detailed usage):\n";
      for (const auto &argument : parser.m_optional_arguments) {
        if (argument.m_group_idx == i_group + 1 && !argument.m_is_hidden) {
          stream.width(static_cast<std::streamsize>(longest_arg_length));
          stream << argument;
        }
      }
    }

    bool has_visible_subcommands = false;
    for (const auto &[command, index] : parser.m_subparser_map) {
      if (!parser.m_subparsers.at(index).m_suppress) {
        has_visible_subcommands = true;
      }
    }

    if (has_visible_subcommands) {
      stream << (parser.m_positional_arguments.empty()
                     ? (parser.m_optional_arguments.empty() ? "" : "\n")
                     : "\n")
             << "Subcommands:\n";
      for (const auto &[command, index] : parser.m_subparser_map) {
        const auto &subparser = parser.m_subparsers.at(index);
        if (subparser.m_suppress) {
          continue;
        }

        stream << std::setw(2) << " ";
        stream << std::setw(static_cast<int>(longest_arg_length - 2))
               << command;
        stream << " " << subparser.m_description << "\n";
      }
    }

    if (!parser.m_epilog.empty()) {
      stream << '\n';
      stream << parser.m_epilog << "\n\n";
    }
  }

  // Format help message
  auto help() const -> std::stringstream {
    std::stringstream out;
    out << *this;
    return out;
  }

  // Sets the maximum width for a line of the Usage message
  ArgumentParser &set_usage_max_line_width(size_t w) {
    this->m_usage_max_line_width = w;
    return *this;
  }

  // Asks to display arguments of mutually exclusive group on separate lines in
  // the Usage message
  ArgumentParser &set_usage_break_on_mutex() {
    this->m_usage_break_on_mutex = true;
    return *this;
  }

  // Format usage part of help only
  auto usage() const -> std::string {
    std::stringstream stream;

    std::string curline("Usage: ");
    curline += this->m_parser_path;
    const bool multiline_usage =
        this->m_usage_max_line_width < (std::numeric_limits<std::size_t>::max)();
    const size_t indent_size = curline.size();

    // Groups are told apart by index (std::nullopt for none) instead of by
    // the group's address. The parser is a parameter, not a capture: Safe C++
    // lets a named lambda capture by reference only the function's own
    // locals, not this.
    const auto deal_with_options_of_group = [&](const ArgumentParser &self,
                                                std::size_t group_idx) {
      bool found_options = false;
      // Add any options inline here
      std::optional<std::size_t> cur_mutex;
      int usage_newline_counter = -1;
      for (std::size_t arg_idx = 0;
           arg_idx < self.m_optional_arguments.size(); ++arg_idx) {
        const auto &argument = self.m_optional_arguments.at(arg_idx);
        if (argument.m_is_hidden) {
          continue;
        }
        if (multiline_usage) {
          if (argument.m_group_idx != group_idx) {
            continue;
          }
          if (usage_newline_counter != argument.m_usage_newline_counter) {
            if (usage_newline_counter >= 0) {
              if (curline.size() > indent_size) {
                stream << curline << std::endl;
                curline = std::string(indent_size, ' ');
              }
            }
            usage_newline_counter = argument.m_usage_newline_counter;
          }
        }
        found_options = true;
        const std::string arg_inline_usage = argument.get_inline_usage();
        const std::optional<std::size_t> arg_mutex =
            self.get_belonging_mutex(ArgumentRef{false, arg_idx});
        if (cur_mutex.has_value() && !arg_mutex.has_value()) {
          curline += ']';
          if (self.m_usage_break_on_mutex) {
            stream << curline << std::endl;
            curline = std::string(indent_size, ' ');
          }
        } else if (!cur_mutex.has_value() && arg_mutex.has_value()) {
          if ((self.m_usage_break_on_mutex && curline.size() > indent_size) ||
              curline.size() + 3 + arg_inline_usage.size() >
                  self.m_usage_max_line_width) {
            stream << curline << std::endl;
            curline = std::string(indent_size, ' ');
          }
          curline += " [";
        } else if (cur_mutex.has_value() && arg_mutex.has_value()) {
          if (cur_mutex != arg_mutex) {
            curline += ']';
            if (self.m_usage_break_on_mutex ||
                curline.size() + 3 + arg_inline_usage.size() >
                    self.m_usage_max_line_width) {
              stream << curline << std::endl;
              curline = std::string(indent_size, ' ');
            }
            curline += " [";
          } else {
            curline += '|';
          }
        }
        cur_mutex = arg_mutex;
        if (curline.size() != indent_size &&
            curline.size() + 1 + arg_inline_usage.size() >
            self.m_usage_max_line_width) {
          stream << curline << std::endl;
          curline = std::string(indent_size, ' ');
          curline += " ";
        } else if (!cur_mutex.has_value()) {
          curline += " ";
        }
        curline += arg_inline_usage;
      }
      if (cur_mutex.has_value()) {
        curline += ']';
      }
      return found_options;
    };

    const bool found_options = deal_with_options_of_group(*this, 0);

    if (found_options && multiline_usage &&
        !this->m_positional_arguments.empty()) {
      stream << curline << std::endl;
      curline = std::string(indent_size, ' ');
    }
    // Put positional arguments after the optionals
    for (const auto &argument : this->m_positional_arguments) {
      if (argument.m_is_hidden) {
        continue;
      }
      const std::string pos_arg = !argument.m_metavar.empty()
                                      ? argument.m_metavar
                                      : argument.m_names.front();
      if (curline.size() + 1 + pos_arg.size() > this->m_usage_max_line_width) {
        stream << curline << std::endl;
        curline = std::string(indent_size, ' ');
      }
      curline += " ";
      if (argument.m_num_args_range.get_min() == 0 &&
          !argument.m_num_args_range.is_right_bounded()) {
        curline += "[";
        curline += pos_arg;
        curline += "]...";
      } else if (argument.m_num_args_range.get_min() == 1 &&
                 !argument.m_num_args_range.is_right_bounded()) {
        curline += pos_arg;
        curline += "...";
      } else {
        curline += pos_arg;
      }
    }

    if (multiline_usage) {
      // Display options of other groups
      for (std::size_t i = 0; i < m_group_names.size(); ++i) {
        stream << curline << std::endl << std::endl;
        stream << m_group_names[i] << ":" << std::endl;
        curline = std::string(indent_size, ' ');
        deal_with_options_of_group(*this, i + 1);
      }
    }

    stream << curline;

    // Put subcommands after positional arguments
    if (!m_subparser_map.empty()) {
      stream << " {";
      std::size_t i{0};
      for (const auto &[command, index] : m_subparser_map) {
        if (m_subparsers.at(index).m_suppress) {
          continue;
        }

        if (i == 0) {
          stream << command;
        } else {
          stream << "," << command;
        }
        ++i;
      }
      stream << "}";
    }

    return stream.str();
  }

  // Printing the one and only help message
  // I've stuck with a simple message format, nothing fancy.
  [[deprecated("Use cout << program; instead.  See also help().")]] std::string
  print_help() const {
    auto out = help().str();
    std::printf("%s", out.c_str());
    return out;
  }

  // Takes a copy of the subparser: upstream kept a reference to the caller's
  // parser, which Safe C++ rejects (it could die before parse_args uses it).
  // Read the parsed subcommand back with at<ArgumentParser>(name).
  void add_subparser(const ArgumentParser &parser) {
    ArgumentParser copy = parser;
    copy.m_parser_path = m_program_name + " " + parser.m_program_name;
    m_subparsers.push_back(std::move(copy));
    m_subparser_map.insert_or_assign(parser.m_program_name,
                                     m_subparsers.size() - 1);
    m_subparser_used.insert_or_assign(parser.m_program_name, false);
  }

  void set_suppress(bool suppress) { m_suppress = suppress; }

protected:
  // Where an argument lives: arguments are kept in two vectors, so the name
  // map holds a vector and an index instead of a list iterator (Safe C++
  // bans keeping list and map iterators).
  struct ArgumentRef {
    bool m_positional = false;
    std::size_t m_index = 0;
  };

  struct MutexGroupData {
    bool m_required = false;
    std::vector<ArgumentRef> m_elements;
  };

  const Argument &argument_at(const ArgumentRef &ref) const {
    return ref.m_positional ? m_positional_arguments.at(ref.m_index)
                            : m_optional_arguments.at(ref.m_index);
  }
  Argument &argument_at(const ArgumentRef &ref) {
    return ref.m_positional ? m_positional_arguments.at(ref.m_index)
                            : m_optional_arguments.at(ref.m_index);
  }

  ArgumentRef find_argument(std::string_view arg_name) const {
    std::string name(arg_name);
    if (m_argument_map.contains(name)) {
      return m_argument_map.at(name);
    }
    if (!is_valid_prefix_char(arg_name.front())) {
      const auto legal_prefix_char = get_any_valid_prefix_char();
      const auto prefix = std::string(1, legal_prefix_char);

      // "-" + arg_name
      name = prefix + name;
      if (m_argument_map.contains(name)) {
        return m_argument_map.at(name);
      }
      // "--" + arg_name
      name = prefix + name;
      if (m_argument_map.contains(name)) {
        return m_argument_map.at(name);
      }
    }
    throw std::logic_error("No such argument: " + std::string(arg_name));
  }

  ArgumentRef add_argument_ref(std::vector<std::string> names) {
    Argument argument(m_prefix_chars, std::move(names));
    argument.set_usage_newline_counter(m_usage_newline_counter);
    argument.set_group_idx(m_group_names.size());
    ArgumentRef ref;
    if (!argument.m_is_optional) {
      m_positional_arguments.push_back(std::move(argument));
      ref = ArgumentRef{true, m_positional_arguments.size() - 1};
    } else {
      m_optional_arguments.push_back(std::move(argument));
      ref = ArgumentRef{false, m_optional_arguments.size() - 1};
    }
    index_argument(ref);
    return ref;
  }

  Argument &add_argument_names(std::vector<std::string> names) {
    return argument_at(add_argument_ref(std::move(names)));
  }

  void add_parent(const ArgumentParser &parent_parser) {
    for (const auto &argument : parent_parser.m_positional_arguments) {
      m_positional_arguments.push_back(argument);
      index_argument(ArgumentRef{true, m_positional_arguments.size() - 1});
    }
    for (const auto &argument : parent_parser.m_optional_arguments) {
      m_optional_arguments.push_back(argument);
      index_argument(ArgumentRef{false, m_optional_arguments.size() - 1});
    }
  }

  // The help and version actions, run by the parser right after their
  // argument is consumed, as upstream's actions were.
  void run_builtin_action(Argument::Builtin builtin) const {
    if (builtin == Argument::Builtin::help) {
      std::printf("%s", help().str().c_str());
      if (m_exit_on_default_arguments) {
        details::exit_process(0);
      }
    } else if (builtin == Argument::Builtin::version) {
      std::printf("%s\n", m_version.c_str());
      if (m_exit_on_default_arguments) {
        details::exit_process(0);
      }
    }
  }

  std::size_t consume_argument(const ArgumentRef &ref,
                               const std::vector<std::string> &args,
                               std::size_t start, std::size_t end,
                               std::string used_name = {},
                               bool force_positional = false) {
    const std::size_t next = argument_at(ref).consume(
        args, start, end, std::move(used_name), false, force_positional);
    run_builtin_action(argument_at(ref).m_builtin);
    return next;
  }

  void validate_parsed_arguments() const {
    // Check if all arguments are parsed
    for ([[maybe_unused]] const auto &[unused, ref] : m_argument_map) {
      argument_at(ref).validate();
    }

    // Check each mutually exclusive group and make sure
    // there are no constraint violations
    for (const auto &group : m_mutually_exclusive_groups) {
      auto mutex_argument_used{false};
      std::optional<ArgumentRef> mutex_argument_it;
      for (const ArgumentRef &ref : group.m_elements) {
        const Argument &arg = argument_at(ref);
        if (!mutex_argument_used && arg.m_is_used) {
          mutex_argument_used = true;
          mutex_argument_it = ref;
        } else if (mutex_argument_used && arg.m_is_used) {
          // Violation
          throw std::runtime_error(
              "Argument '" + arg.get_usage_full() + "' not allowed with '" +
              argument_at(mutex_argument_it.value()).get_usage_full() + "'");
        }
      }

      if (!mutex_argument_used && group.m_required) {
        // at least one argument from the group is
        // required
        std::string argument_names{};
        std::size_t i = 0;
        std::size_t size = group.m_elements.size();
        for (const ArgumentRef &ref : group.m_elements) {
          const Argument &arg = argument_at(ref);
          if (i + 1 == size) {
            // last
            argument_names += std::string("'") + arg.get_usage_full() + std::string("' ");
          } else {
            argument_names += std::string("'") + arg.get_usage_full() + std::string("' or ");
          }
          i += 1;
        }
        throw std::runtime_error("One of the arguments " + argument_names +
                                 "is required");
      }
    }
  }

  std::optional<std::size_t>
  get_belonging_mutex(const ArgumentRef &arg) const {
    for (std::size_t i = 0; i < m_mutually_exclusive_groups.size(); ++i) {
      for (const auto &ref : m_mutually_exclusive_groups.at(i).m_elements) {
        if (ref.m_positional == arg.m_positional &&
            ref.m_index == arg.m_index) {
          return i;
        }
      }
    }
    return std::nullopt;
  }

  bool is_valid_prefix_char(char c) const {
    return m_prefix_chars.find(c) != std::string::npos;
  }

  char get_any_valid_prefix_char() const { return m_prefix_chars[0]; }

  /*
   * Pre-process this argument list. Anything starting with "--", that
   * contains an =, where the prefix before the = has an entry in the
   * options table, should be split.
   *
   * Also detects a lone "--" pseudo-argument (when '-' is a legal prefix
   * char and no argument is explicitly named "--"): everything from that
   * point on is forced to be treated as positional, and the "--" itself is
   * removed from the returned list. The returned index marks the position,
   * in the returned argument list, where forced-positional parsing begins.
   */
  std::pair<std::vector<std::string>, std::optional<std::size_t>>
  preprocess_arguments(const std::vector<std::string> &raw_arguments) const {
    std::vector<std::string> arguments{};
    // A copy the lambdas below can capture: Safe C++ lets a named lambda
    // capture by reference only the function's own locals, not this.
    const std::string prefix_chars = m_prefix_chars;
    for (const auto &arg : raw_arguments) {

      const auto argument_starts_with_prefix_chars =
          [&prefix_chars](const std::string &a) -> bool {
        if (!a.empty()) {

          const auto legal_prefix = [&prefix_chars](char c) -> bool {
            return prefix_chars.find(c) != std::string::npos;
          };

          // Windows-style
          // if '/' is a legal prefix char
          // then allow single '/' followed by argument name, followed by an
          // assign char, e.g., ':' e.g., 'test.exe /A:Foo'
          const auto windows_style = legal_prefix('/');

          if (windows_style) {
            if (legal_prefix(a[0])) {
              return true;
            }
          } else {
            // Slash '/' is not a legal prefix char
            // For all other characters, only support long arguments
            // i.e., the argument must start with 2 prefix chars, e.g,
            // '--foo' e,g, './test --foo=Bar -DARG=yes'
            if (a.size() > 1) {
              return (legal_prefix(a[0]) && legal_prefix(a[1]));
            }
          }
        }
        return false;
      };

      // Check that:
      // - We don't have an argument named exactly this
      // - The argument starts with a prefix char, e.g., "--"
      // - The argument contains an assign char, e.g., "="
      auto assign_char_pos = arg.find_first_of(m_assign_chars);

      if (!m_argument_map.contains(arg) &&
          argument_starts_with_prefix_chars(arg) &&
          assign_char_pos != std::string::npos) {
        // Get the name of the potential option, and check it exists
        std::string opt_name = arg.substr(0, assign_char_pos);
        if (m_argument_map.contains(opt_name)) {
          // This is the name of an option! Split it into two parts
          arguments.push_back(std::move(opt_name));
          arguments.push_back(arg.substr(assign_char_pos + 1));
          continue;
        }
      }
      // If we've fallen through to here, then it's a standard argument
      arguments.push_back(arg);
    }

    // Detect a lone "--" separator: everything after it is forced to be
    // parsed as positional, mirroring Python's argparse behaviour. Only
    // applies when '-' is a legal prefix char and "--" isn't itself the
    // name of a defined argument.
    std::optional<std::size_t> separator_index;
    if (m_prefix_chars.find('-') != std::string::npos &&
        !m_argument_map.contains("--")) {
      // By index: Safe C++ bans std::distance and erase at an iterator.
      for (std::size_t i = 0; i < arguments.size(); ++i) {
        if (arguments.at(i) == "--") {
          separator_index = i;
          break;
        }
      }
      if (separator_index.has_value()) {
        std::vector<std::string> rest;
        for (std::size_t i = 0; i < arguments.size(); ++i) {
          if (i != *separator_index) {
            rest.push_back(std::move(arguments.at(i)));
          }
        }
        arguments = std::move(rest);
      }
    }

    return {arguments, separator_index};
  }

  // The remaining arguments from index start on, for a subparser.
  static std::vector<std::string>
  arguments_from(const std::vector<std::string> &arguments,
                 std::size_t start) {
    std::vector<std::string> rest;
    for (std::size_t i = start; i < arguments.size(); ++i) {
      rest.push_back(arguments.at(i));
    }
    return rest;
  }

  /*
   * @throws std::runtime_error in case of any invalid argument
   */
  // Walks the arguments by index instead of by iterator (Safe C++ bans
  // std::next, std::prev and iterator ranges).
  void parse_args_internal(const std::vector<std::string> &raw_arguments) {
    auto [arguments, separator_index] = preprocess_arguments(raw_arguments);
    if (m_program_name.empty() && !arguments.empty()) {
      m_program_name = arguments.front();
    }
    auto end = arguments.size();
    std::size_t positional_argument_it = 0;
    for (std::size_t it = arguments.empty() ? 0 : 1; it != end;) {
      const auto current_argument = arguments.at(it);
      const bool force_positional =
          separator_index.has_value() && it >= *separator_index;
      if (force_positional ||
          Argument::is_positional(current_argument, m_prefix_chars)) {
        if (positional_argument_it == m_positional_arguments.size()) {

          // Check sub-parsers
          if (m_subparser_map.contains(current_argument)) {

            // build list of remaining args
            const auto unprocessed_arguments = arguments_from(arguments, it);

            // invoke subparser
            m_is_parsed = true;
            m_subparser_used[current_argument] = true;
            return m_subparsers.at(m_subparser_map.at(current_argument))
                .parse_args(unprocessed_arguments);
          }

          if (m_positional_arguments.empty()) {

            // Ask the user if they argument they provided was a typo
            // for some sub-parser,
            // e.g., user provided `git totes` instead of `git notes`
            if (!m_subparser_map.empty()) {
              throw std::runtime_error(
                  "Failed to parse '" + current_argument + "', did you mean '" +
                  std::string{details::get_most_similar_string(
                      m_subparser_map, current_argument)} +
                  "'");
            }

            // Ask the user if they meant to use a specific optional argument
            if (!m_optional_arguments.empty()) {
              for (const auto &opt : m_optional_arguments) {
                if (!opt.m_implicit_value.has_value()) {
                  // not a flag, requires a value
                  if (!opt.m_is_used) {
                    throw std::runtime_error(
                        "Zero positional arguments expected, did you mean " +
                        opt.get_usage_full());
                  }
                }
              }

              throw std::runtime_error("Zero positional arguments expected");
            } else {
              throw std::runtime_error("Zero positional arguments expected");
            }
          } else {
            throw std::runtime_error("Maximum number of positional arguments "
                                     "exceeded, failed to parse '" +
                                     current_argument + "'");
          }
        }
        auto argument = positional_argument_it++;

        // Deal with the situation of <positional_arg1>... <positional_arg2>
        if (m_positional_arguments.at(argument).m_num_args_range.get_min() == 1 &&
            m_positional_arguments.at(argument).m_num_args_range.get_max() == (std::numeric_limits<std::size_t>::max)() &&
            positional_argument_it != m_positional_arguments.size() &&
            positional_argument_it + 1 == m_positional_arguments.size() &&
            m_positional_arguments.at(positional_argument_it).m_num_args_range.get_min() == 1 &&
            m_positional_arguments.at(positional_argument_it).m_num_args_range.get_max() == 1 ) {
          if (it + 1 != end) {
            consume_argument(ArgumentRef{true, positional_argument_it},
                             arguments, end - 1, end, {}, force_positional);
            end = end - 1;
          } else {
            throw std::runtime_error("Missing " + m_positional_arguments.at(positional_argument_it).m_names.front());
          }
        }

        it = consume_argument(ArgumentRef{true, argument}, arguments, it, end,
                              {}, force_positional);
        continue;
      }

      if (m_argument_map.contains(current_argument)) {
        const ArgumentRef argument = m_argument_map.at(current_argument);
        it = consume_argument(argument, arguments, it + 1, end,
                              current_argument);
      } else if (const auto &compound_arg = current_argument;
                 compound_arg.size() > 1 &&
                 is_valid_prefix_char(compound_arg[0]) &&
                 !is_valid_prefix_char(compound_arg[1])) {
        ++it;
        for (std::size_t j = 1; j < compound_arg.size(); j++) {
          auto hypothetical_arg = std::string{compound_arg[0], compound_arg[j]};
          if (m_argument_map.contains(hypothetical_arg)) {
            const ArgumentRef argument = m_argument_map.at(hypothetical_arg);
            it = consume_argument(argument, arguments, it, end,
                                  hypothetical_arg);
          } else {
            throw std::runtime_error("Unknown argument: " + current_argument);
          }
        }
      } else {
        throw std::runtime_error("Unknown argument: " + current_argument);
      }
    }
    m_is_parsed = true;
  }

  /*
   * Like parse_args_internal but collects unused args into a vector<string>
   */
  std::vector<std::string>
  parse_known_args_internal(const std::vector<std::string> &raw_arguments) {
    auto [arguments, separator_index] = preprocess_arguments(raw_arguments);

    std::vector<std::string> unknown_arguments{};

    if (m_program_name.empty() && !arguments.empty()) {
      m_program_name = arguments.front();
    }
    auto end = arguments.size();
    std::size_t positional_argument_it = 0;
    for (std::size_t it = arguments.empty() ? 0 : 1; it != end;) {
      const auto current_argument = arguments.at(it);
      const bool force_positional =
          separator_index.has_value() && it >= *separator_index;
      if (force_positional ||
          Argument::is_positional(current_argument, m_prefix_chars)) {
        if (positional_argument_it == m_positional_arguments.size()) {

          // Check sub-parsers
          if (m_subparser_map.contains(current_argument)) {

            // build list of remaining args
            const auto unprocessed_arguments = arguments_from(arguments, it);

            // invoke subparser
            m_is_parsed = true;
            m_subparser_used[current_argument] = true;
            auto subparser_unknown_arguments =
                m_subparsers.at(m_subparser_map.at(current_argument))
                    .parse_known_args_internal(unprocessed_arguments);
            for (auto &unknown : subparser_unknown_arguments) {
              unknown_arguments.push_back(std::move(unknown));
            }
            return unknown_arguments;
          }

          // save current argument as unknown and go to next argument
          unknown_arguments.push_back(current_argument);
          ++it;
        } else {
          // current argument is the value of a positional argument
          // consume it
          auto argument = positional_argument_it++;
          it = consume_argument(ArgumentRef{true, argument}, arguments, it,
                                end, {}, force_positional);
        }
        continue;
      }

      if (m_argument_map.contains(current_argument)) {
        const ArgumentRef argument = m_argument_map.at(current_argument);
        it = consume_argument(argument, arguments, it + 1, end,
                              current_argument);
      } else if (const auto &compound_arg = current_argument;
                 compound_arg.size() > 1 &&
                 is_valid_prefix_char(compound_arg[0]) &&
                 !is_valid_prefix_char(compound_arg[1])) {
        ++it;
        for (std::size_t j = 1; j < compound_arg.size(); j++) {
          auto hypothetical_arg = std::string{compound_arg[0], compound_arg[j]};
          if (m_argument_map.contains(hypothetical_arg)) {
            const ArgumentRef argument = m_argument_map.at(hypothetical_arg);
            it = consume_argument(argument, arguments, it, end,
                                  hypothetical_arg);
          } else {
            unknown_arguments.push_back(current_argument);
            break;
          }
        }
      } else {
        // current argument is an optional-like argument that is unknown
        // save it and move to next argument
        unknown_arguments.push_back(current_argument);
        ++it;
      }
    }
    m_is_parsed = true;
    return unknown_arguments;
  }

  // Used by print_help.
  std::size_t get_length_of_longest_argument() const {
    if (m_argument_map.empty()) {
      return 0;
    }
    std::size_t max_size = 0;
    for ([[maybe_unused]] const auto &[unused, ref] : m_argument_map) {
      max_size =
          std::max<std::size_t>(max_size, argument_at(ref).get_arguments_length());
    }
    for ([[maybe_unused]] const auto &[command, unused] : m_subparser_map) {
      max_size = std::max<std::size_t>(max_size, command.size());
    }
    return max_size;
  }

  void index_argument(const ArgumentRef &ref) {
    // A copy: the checker cannot tell that argument_at() and m_argument_map
    // are different members, so a borrow of the names would overlap the
    // insert below.
    const auto names = argument_at(ref).m_names;
    for (const auto &name : names) {
      m_argument_map.insert_or_assign(name, ref);
    }
  }

  std::string m_program_name;
  std::string m_version;
  std::string m_description;
  std::string m_epilog;
  bool m_exit_on_default_arguments = true;
  std::string m_prefix_chars{"-"};
  std::string m_assign_chars{"="};
  bool m_is_parsed = false;
  std::vector<Argument> m_positional_arguments;
  std::vector<Argument> m_optional_arguments;
  std::map<std::string, ArgumentRef> m_argument_map;
  std::string m_parser_path;
  std::vector<ArgumentParser> m_subparsers;
  std::map<std::string, std::size_t> m_subparser_map;
  std::map<std::string, bool> m_subparser_used;
  std::vector<MutexGroupData> m_mutually_exclusive_groups;
  bool m_suppress = false;
  std::size_t m_usage_max_line_width = (std::numeric_limits<std::size_t>::max)();
  bool m_usage_break_on_mutex = false;
  int m_usage_newline_counter = 0;
  std::vector<std::string> m_group_names;
};

} // namespace argparse

// The std::formatter specializations are gone: std::format_context is not
// on the Safe C++ library list. Format with operator<< or help() instead.
