// expect: 'r' points into 'm', which a later call may move or free before 'r' is used
#include <cstdio>
#include <list>
#include <map>
#include <string>
#include <vector>
struct [[gsl::Pointer]] MR {
  std::map<int, int> &m;
  MR(std::map<int, int> &x) : m(x) {}
  int &at(int k) const { return m.at(k); }
  void drop(int k) const { m.erase(k); }
};
int main() {
  std::map<int, int> m{{1, 2}};
  MR w(m);
  int &r = w.at(1);
  w.drop(1);
  std::printf("%d\n", r);
}
