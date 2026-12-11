// expect: 'r' points into 's', which a later call may move or free before 'r' is used
#include <cstdio>
#include <vector>
struct S {
  std::vector<int> v{1};
  std::vector<int> &vec() { return v; }
  const int &first() const { return v[0]; }
};
int main() {
  S s;
  std::vector<int> &w = s.vec();
  const int &r = s.first();
  for (int i = 0; i < 100; i++)
    w.push_back(i);
  std::printf("%d\n", r);
}
