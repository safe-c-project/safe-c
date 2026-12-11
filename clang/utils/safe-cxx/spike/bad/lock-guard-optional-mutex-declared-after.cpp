// expect: a variable whose destructor may read what it borrows, holding a borrow of a variable declared after it
// A guard holds its mutex: destroying it after the mutex unlocks freed memory.
#include <mutex>
#include <optional>
#include <string>
struct L {
  std::string s = std::string(40, 'x');
  void lock() {}
  void unlock() {
    volatile char c = s[0];
    (void)c;
  }
};
int main() {
  std::optional<std::lock_guard<L>> g;
  L m;
  g.emplace(m);
  return 0;
}
