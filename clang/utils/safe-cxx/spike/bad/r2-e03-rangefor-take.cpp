// expect: a temporary of a class that holds a borrow
#include <ranges>
#include <vector>
int main() {
  std::vector<int> v{1, 2, 3, 4};
  int s = 0;
  for (int x : v | std::views::take(10)) {
    v.push_back(x);
    s += x;
  }
  return s;
}
