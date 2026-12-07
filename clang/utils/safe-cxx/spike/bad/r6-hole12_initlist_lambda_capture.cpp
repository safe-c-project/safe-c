// expect: stack memory associated with temporary object is returned
#include <initializer_list>
auto mk() {
  std::initializer_list<int> il = {1, 2, 3};
  return [il] {
    int t = 0;
    for (int x : il)
      t += x;
    return t;
  };
}
int main() { return mk()() - 6; }
