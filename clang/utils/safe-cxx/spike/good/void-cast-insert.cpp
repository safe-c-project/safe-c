// A set's insert result cast to void is thrown away as a bare statement's is (#200).
#include <set>
#include <unordered_set>

void cast_to_void(std::unordered_set<int>& us, std::set<int>& os) {
  (void)us.insert(1);
  static_cast<void>(os.insert(2));
}
bool bare_and_second(std::unordered_set<int>& us, std::set<int>& os) {
  us.insert(1);
  os.insert(2);
  return us.insert(3).second && os.insert(4).second;
}
int main() { return 0; }
