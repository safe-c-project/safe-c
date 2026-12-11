// expect: a monitor method calling another on this
#include <mutex>
#include <memory>
#include <thread>
#include <vector>
#include <utility>
class M {
  std::mutex mu_;
  int x_ = 0;
public:
  void bump() { std::scoped_lock l(mu_); x_++; }
  void twice() { std::scoped_lock l(mu_); bump(); }
};
int main() { auto a = std::make_shared<M>(); a->twice(); return 0; }
