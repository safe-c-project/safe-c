// expect: temporary object does not live long enough
#include <initializer_list>
std::initializer_list<int> id(std::initializer_list<int> x) { return x; }
int main() {
  auto il = id({1, 2, 3});
  int t = 0;
  for (int x : il)
    t += x;
  return t - 6;
}
