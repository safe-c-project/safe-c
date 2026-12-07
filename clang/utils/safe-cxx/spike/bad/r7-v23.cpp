// expect: 'x' points into 'vec', which a later call may move or free before 'x' is used
#include <cstdio>
#include <span>
#include <string>
#include <vector>
struct [[gsl::Pointer]] W {
  std::vector<int> &v;
  W(std::vector<int> &x) : v(x) {}
  int &first() { return v.front(); }
  void grow() {
    for (int i = 0; i < 100; i++)
      v.push_back(i);
  }
  void clear() {
    v.clear();
    v.shrink_to_fit();
  }
};
int main() {
  std::vector<int> vec{1};
  W w(vec);
  for (int &x : vec) {
    w.clear();
    std::printf("%d\n", x);
  }
}
