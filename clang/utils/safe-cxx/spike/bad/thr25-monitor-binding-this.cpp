// expect: a monitor method that does not lock first
#include <mutex>
class M {
public:
  void bump(int n) { auto &[m, t] = *this; t += n; }
  int total() { std::scoped_lock g(m_); return total_; }
private:
  std::mutex m_;
  int total_ = 0;
};
int main() { M m; m.bump(2); return m.total() == 2 ? 0 : 1; }
