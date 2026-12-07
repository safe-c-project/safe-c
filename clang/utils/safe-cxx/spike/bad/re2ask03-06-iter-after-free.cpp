// expect: local variable 'v' does not live long enough
// Ask 03/07 hostile: an iterator into a destroyed vector, with dangling
// warnings set to warning.
#include <span>
#include <string>
#include <string_view>
#include <vector>
#pragma clang diagnostic warning "-Wdangling"
int main() {
  std::vector<int>::iterator it;
  {
    std::vector<int> v(4);
    it = v.begin();
  }
  return *it;
}
