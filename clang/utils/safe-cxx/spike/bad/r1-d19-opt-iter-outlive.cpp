// expect: a variable whose type holds a borrow inside a class
#include <optional>
#include <vector>
int main() {
  std::optional<std::vector<int>::iterator> o;
  {
    std::vector<int> v{1};
    o = v.begin();
  }
  return **o;
}
