// expect: a variable whose type holds a borrow inside a class
#include <tuple>
#include <vector>
int main() {
  std::vector<int> v{1};
  auto t = std::tie(v[0]);
  v.resize(1000);
  return std::get<0>(t);
}
