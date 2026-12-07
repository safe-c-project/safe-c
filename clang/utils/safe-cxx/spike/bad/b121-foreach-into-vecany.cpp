// expect: a std::any holding a reference, view, iterator or a lambda that borrows
#include <algorithm>
#include <any>
#include <string>
#include <vector>
int main() {
  std::vector<std::any> as;
  std::vector<int> v(1, 0);
  {
    const std::string t(64, 'a');
    as.emplace_back(std::for_each(v.begin(), v.end(), [&t](int x) { (void)t; (void)x; }));
  }
  return (int)as.size();
}
