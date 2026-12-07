// expect: changing an object shared through std::shared_ptr
#include <memory>
#include <vector>
int main() {
  auto p = std::make_shared<std::vector<int>>();
  auto g = [=] { return (int)p->size(); };
  p->push_back(1);
  return g();
}
