// expect: std::shared_mutex is not allowed in Safe C++
// A raw reader lock does not stop a method from writing a field under it
// (#180): safe::synchronized<T> hands readers only const T&.
#include <mutex>
#include <shared_mutex>

class BadSharedWriter {
  std::shared_mutex mu_;
  int value_ = 0;

public:
  void racy_write(int next) {
    std::shared_lock lock(mu_);
    value_ = next;
  }
};

int main() {
  BadSharedWriter w;
  w.racy_write(1);
  return 0;
}
