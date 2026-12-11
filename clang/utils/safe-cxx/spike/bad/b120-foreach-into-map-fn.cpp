// expect: a std::function holding a reference, view, iterator or a lambda that borrows
#include <algorithm>
#include <functional>
#include <map>
#include <string>
#include <vector>
int main() {
  std::map<int, std::function<int(int)>> m;
  std::vector<int> v(1, 0);
  {
    const std::string t(64, 'a');
    m.try_emplace(7, std::for_each(v.begin(), v.end(), [&t](int x) { return (int)t[3] + x; }));
  }
  return m[7](1);
}
