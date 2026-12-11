// expect: temporary object does not live long enough
#include <initializer_list>
int main() {
  std::initializer_list<int> il;
  il = {1, 2, 3};
  int t = 0;
  for (int x : il)
    t += x;
  return t - 6;
}
