// expect: a std::function holding a reference, view, iterator or a lambda that borrows
#include <algorithm>
#include <functional>
#include <string>
#include <vector>
int main() {
  std::vector<std::function<int(int)>> fs;
  std::vector<int> v(1, 0);
  {
    const std::string t(64, 'a');
    fs.emplace_back(std::for_each(v.begin(), v.end(), [&t](int x) { return (int)t[3] + x; }));
  }
  return fs[0](1);
}
