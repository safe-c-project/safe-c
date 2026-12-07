// expect: a monitor method that does not lock first
#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>
class M { public: void add(int n) { std::unique_lock g(m_, std::defer_lock); v_ += n; } private: std::mutex m_; int v_ = 0; }; int main() { M m; m.add(1); }
