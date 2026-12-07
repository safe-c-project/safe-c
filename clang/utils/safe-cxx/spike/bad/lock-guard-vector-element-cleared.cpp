// expect: local variable 'v' is later invalidated
// A guard holds its mutex: destroying it after the mutex unlocks freed memory.
#include <mutex>
#include <string>
#include <vector>
struct L {
  std::string s = std::string(40, 'x');
  void lock() {}
  void unlock() {
    volatile char c = s[0];
    (void)c;
  }
};
int main() {
  std::vector<L> v(1);
  std::lock_guard<L> g(v[0]);
  v.clear();
  return 0;
}
