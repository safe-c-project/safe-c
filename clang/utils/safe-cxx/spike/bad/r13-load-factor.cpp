// expect: setting 'max_load_factor' is not allowed in Safe C++; an infinite or NaN factor leaves the table with no bucke
#include <unordered_set>
#include <limits>
int main() {
  std::unordered_set<int> s;
  for (int i = 0; i < 10; i++) s.insert(i * 1000003);
  s.max_load_factor(std::numeric_limits<float>::max() * 2);
  s.rehash(0);
  std::erase_if(s, [](int x) { return x > 3; });
}
