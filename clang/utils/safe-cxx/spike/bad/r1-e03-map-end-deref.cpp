// expect: using a map, set, list or deque iterator directly
#include <map>
int main() {
  std::map<int, long> m{{1, 1}};
  return m.end()->second;
}
