// A static function's result borrows what its body returns (map), not the key by elision.
#include <map>
#include <utility>
static const int& f4(std::map<int, int>& map, const int& key) {
  return map[key];
}
int main() {
  std::map<int, int> map;
  const int& ref = f4(map, 200);
  int x = ref;
  return x;
}
