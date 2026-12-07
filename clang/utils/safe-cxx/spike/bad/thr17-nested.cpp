// expect: a class nested in a monitor
#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>
class M { public: struct P { static void poke(M& m) { m.v_ = 1; } }; private: std::mutex m_; int v_ = 0; }; int main() { M m; M::P::poke(m); }
