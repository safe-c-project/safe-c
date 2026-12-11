// A lock built from a mutex still works across waits; a span of a user range class is fine when nothing reallocates.
#include <mutex>
#include <condition_variable>
#include <span>
#include <vector>
struct Bag { std::vector<int> v_{1, 2, 3}; auto begin() { return v_.begin(); } auto end() { return v_.end(); } };
int main() {
  Bag b;
  std::span<int> s(b);
  int t = s[0];
  std::mutex m; { std::lock_guard<std::mutex> g(m); t += 1; }
  return t == 2 ? 0 : 1;
}
