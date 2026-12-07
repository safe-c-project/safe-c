// expect: reaching a non-const object through a const std::unique_ptr
#include <memory>
#include <vector>
struct Owner {
  std::unique_ptr<std::vector<int>> p =
      std::make_unique<std::vector<int>>(3, 1);
};
int main() {
  std::shared_ptr<const Owner> sp = std::make_shared<const Owner>();
  auto sp2 = sp;
  const int &r = (*sp->p)[0];
  sp2->p->clear();
  sp2->p->shrink_to_fit();
  return r;
}
