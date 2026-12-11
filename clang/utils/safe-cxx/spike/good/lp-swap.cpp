#include <string>
#include <string_view>
// A method's contract may bind the result's lifetime parameters to the
// object's in any order; the caller follows it.
struct [[clang::lifetime_params(key, val)]] Entry {
  [[clang::lifetime(key)]] std::string_view k;
  [[clang::lifetime(val)]] std::string_view v;
  [[clang::lifetimes(key = a, val = b)]]
  Entry(std::string_view a, std::string_view b) : k(a), v(b) {}
  [[clang::lifetimes(key = val, val = key)]] Entry swapped() const { return Entry(v, k); }
};
int main() {
  std::string val = "value";
  // The key's source ends here, and the swapped entry's value is that key.
  Entry s = Entry(std::string("a key long enough to live on the heap"), val).swapped();
  std::string_view k = s.k;
  return k == "value" ? 0 : 1;
}
