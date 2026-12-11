// expect: a monitor method that returns a borrow or a shared object
#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>
class M { public: int& get() { std::scoped_lock g(m_); return v_; } private: std::mutex m_; int v_ = 0; }; int main() { M m; return m.get(); }
