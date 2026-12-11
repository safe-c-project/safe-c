#include <memory>
#include <string>
struct Count {
  int n = 0;
  void operator()(int *) const {}
};
int main() {
  std::shared_ptr<int> p(nullptr, Count{});
  std::shared_ptr<const std::string> q = std::make_shared<const std::string>(std::string("a"));
  return (int)q->size() + (p == nullptr);
}
