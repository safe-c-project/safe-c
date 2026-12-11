// expect: a monitor method that returns a borrow or a shared object
#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>
class M { public: std::shared_ptr<int> get() { std::scoped_lock g(m_); return p_; } private: std::mutex m_; std::shared_ptr<int> p_ = std::make_shared<int>(0); }; int main() { M m; auto p = m.get(); }
