// safe::join: two threads, each with its own vector, joined before return.
#include <safe/join.hpp>
#include <algorithm>
#include <vector>
int main() {
  std::vector<int> left = {3, 1, 2}, right = {6, 5, 4};
  safe::join([](std::vector<int> &v) { std::sort(v.begin(), v.end()); }, left,
             [](std::vector<int> &v) { std::sort(v.begin(), v.end()); }, right);
  return left[0] + right[0] == 5 ? 0 : 1;
}
