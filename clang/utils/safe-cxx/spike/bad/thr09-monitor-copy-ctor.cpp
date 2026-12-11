// expect: a monitor field of another instance
#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>
class M { public: M() {} M(const M& o) : v_(o.v_) {} private: std::mutex m_; int v_ = 0; }; int main() { M a; M b(a); }
