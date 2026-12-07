#include <mutex>
#include <string>
class Q {
  std::mutex m_;
  int n_ = 0;

public:
  void add() {
    std::scoped_lock g(m_);
    ++n_;
  }
  int get() {
    std::lock_guard g(m_);
    return n_;
  }
};
int main() {
  Q q;
  q.add();
  std::mutex m;
  {
    std::unique_lock u(m);
  }
  return q.get() - 1;
}
