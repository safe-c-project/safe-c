// expect: changing an object shared through std::shared_ptr
// Moving the pointer out makes another owner the code here cannot follow.
#include <memory>
#include <utility>
#include <vector>
struct S { std::vector<int> v{1, 2, 3}; };
void keep(std::shared_ptr<S> p, std::vector<std::shared_ptr<S>>& out) { out.push_back(std::move(p)); }
int main() {
  std::vector<std::shared_ptr<S>> out;
  auto a = std::make_shared<S>();
  a->v.push_back(1);
  keep(std::move(a), out);
  int& r = out[0]->v[0];
  return r;
}
