// expect: a temporary of a class that holds a borrow
// Ask 09 hostile: an iterator kept from insert in a loop, then erased.
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <vector>
int main() {
  std::set<int> s;
  std::set<int>::iterator it;
  for (int i = 0; i < 4; ++i)
    it = s.insert(i).first;
  s.erase(3);
  return *it;
}
