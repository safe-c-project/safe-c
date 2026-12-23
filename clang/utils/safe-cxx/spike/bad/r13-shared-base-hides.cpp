// expect: a std::shared_ptr to a base class that hides what the object shares with this thread is not allowed in Safe C+
#include <memory>
#include <thread>
struct B { int k = 0; };
struct D : B { std::shared_ptr<int> _Nullable n; explicit D(std::shared_ptr<int> x) : n(x) {} ~D() { if (n) *n = 9; } };
int main() {
  auto n = std::make_shared<int>(0);
  std::shared_ptr<const B> p = std::make_shared<D>(n);
  std::jthread t([p = std::move(p)] { });
  *n = 7;
}
