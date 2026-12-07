// expect: reaching a non-const object through a const std::unique_ptr
#include <memory>
#include <vector>
struct S {
  std::unique_ptr<std::vector<int>> p =
      std::make_unique<std::vector<int>>(3, 1);
  void grow() const {
    p->clear();
    p->shrink_to_fit();
  }
};
int main() {
  S s;
  int &r = (*s.p)[0];
  s.grow();
  r = 5;
  return 0;
}
