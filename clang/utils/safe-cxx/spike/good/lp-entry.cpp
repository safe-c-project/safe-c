#include <cstddef>
#include <string>
#include <string_view>
// A class with two lifetime parameters: the key and the value borrow from
// different places, and each is tracked on its own.
struct [[clang::lifetime_params(key, val)]] Entry {
  [[clang::lifetime(key)]] std::string_view k;
  [[clang::lifetime(val)]] std::string_view v;
  [[clang::lifetimes(key = a, val = b)]]
  Entry(std::string_view a, std::string_view b) : k(a), v(b) {}
  [[clang::lifetimes(return = key)]] std::string_view key() const { return k; }
  [[clang::lifetimes(return = val)]] std::string_view value() const { return v; }
};
[[clang::lifetimes(key = a, val = b)]]
Entry make(const std::string &a, const std::string &b) { return Entry(a, b); }

// The value's source is a temporary that ends with the statement; the key's
// source lives on, so the key can still be read.
std::size_t key_after_value_ends(const std::string &owner) {
  Entry e = make(owner, std::string("a value long enough to live on the heap"));
  std::string_view k = e.k;
  return k.size() + (k[0] == 'k');
}

// What a method hands out for the key outlives the value's source.
std::size_t method_result_outlives_value(const std::string &owner) {
  std::string_view k;
  {
    std::string val = "a value long enough to live on the heap";
    Entry e = make(owner, val);
    k = e.key();
    if (e.value().size() != val.size())
      return 0;
  }
  return k.size();
}

// Copies and moves keep each lifetime parameter apart.
std::size_t copies(const std::string &owner) {
  Entry e = make(owner, std::string("a value long enough to live on the heap"));
  Entry c = e;
  Entry m = static_cast<Entry &&>(c);
  Entry a = make(owner, owner);
  a = m;
  return m.k.size() + a.k.size();
}

int main() {
  std::string owner = "key";
  std::size_t n = key_after_value_ends(owner) + method_result_outlives_value(owner) +
                  copies(owner);
  return n == 4 + 3 + 6 ? 0 : 1;
}
