// expect: a monitor field of another instance
#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>
class M { public: static void poke(M& m) { m.v_ = 1; } private: std::mutex m_; int v_ = 0; }; int main() { M m; M::poke(m); }
