// expect: a monitor method that does not lock first
#include <memory>
#include <mutex>
#include <thread>
#include <vector>
class M {
public:
  void bump(int n) { auto &[m, v] = *this; v.push_back(n); }
  int size() { std::scoped_lock g(m_); return (int)v_.size(); }
private:
  std::mutex m_;
  std::vector<int> v_;
};
int main() {
  auto c = std::make_shared<M>();
  { std::jthread t([c] { for (int i = 0; i < 100000; ++i) c->bump(i); });
    for (int i = 0; i < 100000; ++i) c->bump(i); }
  return c->size() > 0 ? 0 : 1;
}
