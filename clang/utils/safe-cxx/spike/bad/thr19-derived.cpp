// expect: a class derived from a monitor
#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>
class M { public: void add(int n) { std::scoped_lock g(m_); v_ += n; } private: std::mutex m_; int v_ = 0; }; class D : public M { int w = 0; }; int main() { D d; }
