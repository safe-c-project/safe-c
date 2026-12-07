// expect: 'r' points into 'vec', which a later call may move or free before 'r' is used
#include <cstdio>
#include <vector>
struct [[gsl::Pointer]] W {
  std::vector<int> &v;
  W(std::vector<int> &x) : v(x) {}
  int &first() { return v.front(); }
  void grow() {
    for (int i = 0; i < 100; i++)
      v.push_back(i);
  }
};
int main() {
  std::vector<int> vec{1};
  W w(vec);
  W w2 = w;
  int &r = w.first();
  w2.grow();
  std::printf("%d\n", r);
}
