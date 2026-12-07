// expect: a monitor method parameter another thread may still reach
#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>
class M { public: void set(std::shared_ptr<int> p) { std::scoped_lock g(m_); p_ = p; } private: std::mutex m_; std::shared_ptr<int> p_; }; int main() { M m; m.set(std::make_shared<int>(0)); }
