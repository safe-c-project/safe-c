// expect: Safe C++ cannot prove 'p->front()' in bounds
#include <vector>
[[clang::annotate("safec_bounds_proven")]] int first(const std::vector<int> *p) { return p->front(); }
int main() {
  std::vector<int> v(1);
  return first(&v);
}
