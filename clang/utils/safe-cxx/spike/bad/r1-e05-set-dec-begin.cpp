// expect: using a map, set, list or deque iterator directly
#include <set>
#include <string>
int main() {
  std::set<std::string> s{"a"};
  auto it = s.begin();
  --it;
  --it;
  return it->size();
}
