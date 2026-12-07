// expect: an argument that overlaps a mutable reference argument
#include <vector>
int main() {
  std::vector<int> v(10, 1);
  std::vector<int> &a = v;
  return std::erase_if(v, [&](int &x) {
    a.resize(1000);
    a.shrink_to_fit();
    return x == 2;
  });
}
