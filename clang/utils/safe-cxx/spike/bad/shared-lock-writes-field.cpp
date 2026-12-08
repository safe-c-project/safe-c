// expect: std::shared_mutex is not allowed in Safe C++
// A reader lock does not stop a method from writing a field under it, and
// other readers hold it at the same time: a data race (#180). Share data
// behind one exclusive lock instead (safe::guarded<T> or a monitor class).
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
