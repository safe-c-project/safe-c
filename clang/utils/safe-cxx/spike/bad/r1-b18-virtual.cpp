// expect: an argument that overlaps a mutable reference argument
#include <vector>
struct B {
  virtual void m(std::vector<int> &v) {}
  virtual ~B() = default;
};
struct D : B {
  void m(std::vector<int> &v) override { v.resize(1000); }
};
void call(B &b, std::vector<int> &v, std::vector<int> &w) {
  int &r = v[0];
  b.m(w);
  (void)(r + 1);
  int y = r;
  (void)y;
}
int main() {
  std::vector<int> v{1};
  D d;
  call(d, v, v);
}
