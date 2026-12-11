// expect: an initializer list of references, views or iterators
#include <string>
#include <string_view>
#include <vector>
int main() {
  std::vector<std::string_view> vs{std::string(100, 'a')};
  return vs[0][50];
}
