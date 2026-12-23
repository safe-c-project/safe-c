// expect: it does not follow the size of a 'std::stack'
#include <stack>
[[clang::annotate("safec_bounds_proven")]] int top(const std::stack<int> &s) { return s.top(); }
int main() {
  std::stack<int> s;
  s.push(1);
  return top(s) - 1;
}
