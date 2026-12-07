// expect: passing a map, set, list or deque iterator
#include <map>
int main() {
  std::map<int, int> m{{1, 2}};
  m.erase(m.end());
  return m.size();
}
