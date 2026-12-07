// expect: 'r' points into 'X', which a later call may move or free before 'r' is used
#include <cstdio>
#include <string>
#include <vector>
struct S {
  S() {}
};
void g(std::vector<int> &c, S) { c.push_back(1); }
void g2(std::vector<int> &c, std::string) { c.push_back(1); }
int main() {
  std::vector<int> X(4);
  try {
    int &r = X[0];
    g(X, S());
    std::printf("%d\n", r);
  } catch (...) {
  }
}
