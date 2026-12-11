// expect: a call through a function pointer that passes or returns a borrow
// A function pointer returning a reference to a number still hides what the result borrows.
#include <vector>
static int &first(int &x) { return x; }
int main() {
  int &(*f)(int &) = first;
  std::vector<int> v{1};
  int &r = f(v[0]);
  v.clear();
  v.shrink_to_fit();
  return r;
}
