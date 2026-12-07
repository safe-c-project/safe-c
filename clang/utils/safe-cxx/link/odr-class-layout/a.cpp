#include <vector>
struct S {
  int n = 0;
};
int peek(const S &s);
int main() {
  std::vector<S> v(1);
  return peek(v[0]);
}
