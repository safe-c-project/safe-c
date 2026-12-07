// expect: an argument that overlaps a mutable reference argument
#include <algorithm>
#include <vector>
int main() {
  std::vector<int> v{1, 2, 3};
  std::for_each(v.begin(), v.end(), [&](int &x) {
    v.resize(1000);
    x = 1;
  });
}
