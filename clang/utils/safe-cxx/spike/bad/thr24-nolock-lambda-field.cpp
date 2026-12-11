// expect: a monitor method that does not lock first
#include <memory>
#include <mutex>
class M {
public:
  int peek() { auto f = [this] { return v_; }; return f(); }
private:
  std::mutex m_;
  int v_ = 0;
};
int main() { M m; return m.peek(); }
