// expect: a condition variable wait's time that is not a local or a temporary
// r21: wait_until reads its deadline by reference after the wait unlocked the monitor (or after the predicate ran),
// and the deadline lived in a unique_ptr another call freed.
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>
using namespace std::chrono;
class Q {
  std::mutex m_;
  std::condition_variable cv_;
  std::unique_ptr<steady_clock::time_point> d_ =
      std::make_unique<steady_clock::time_point>(steady_clock::now() + milliseconds(100));
public:
  int take() {
    std::unique_lock<std::mutex> l(m_);
    std::cv_status a = cv_.wait_until(l, *d_);
    return a == std::cv_status::timeout;
  }
  void put() {
    std::scoped_lock g(m_);
    d_ = std::make_unique<steady_clock::time_point>(steady_clock::now());
    cv_.notify_all();
  }
};
int main() {
  auto q = std::make_shared<Q>();
  std::jthread t([q] { std::this_thread::sleep_for(milliseconds(30)); q->put(); });
  return q->take() == 7;
}
