// expect: moving, swapping or passing a lock
#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>
class M { public: void add(int n) { std::unique_lock g(m_); { auto h = std::move(g); } v_ += n; } private: std::mutex m_; int v_ = 0; }; int main() { M m; m.add(1); }
