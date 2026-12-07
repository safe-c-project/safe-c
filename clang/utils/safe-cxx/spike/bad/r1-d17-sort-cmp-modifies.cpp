// expect: an argument that overlaps a mutable reference argument
#include <algorithm>
#include <vector>
int main() {
  std::vector<int> v(100);
  std::vector<int> &w = v;
  std::sort(v.begin(), v.end(), [&](int a, int b) {
    w.resize(1000);
    return a < b;
  });
}
