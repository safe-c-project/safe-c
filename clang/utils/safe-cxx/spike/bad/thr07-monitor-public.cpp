// expect: a monitor field that is not private
#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>
class M { public: int v_ = 0; void add(int n) { std::scoped_lock g(m_); v_ += n; } private: std::mutex m_; }; int main() { M m; m.add(1); }
