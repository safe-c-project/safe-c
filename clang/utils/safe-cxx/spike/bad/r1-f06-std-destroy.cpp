// expect: 'destroy' is not allowed in Safe C++; it is not on the Safe C++ library list
#include <memory>
#include <string>
#include <vector>
int main() {
  std::vector<std::string> v{std::string(100, 'a')};
  std::destroy(v.begin(), v.end());
  return 0;
}
