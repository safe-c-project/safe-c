// expect: 'Ex{n_}' is handed to a thread that does not own it; the thread may outlive what it points to
#include <memory>
#include <mutex>
#include <thread>
struct Ex { std::shared_ptr<int> n; };
class M { std::mutex m_; std::shared_ptr<int> n_ = std::make_shared<int>(0); public: void go() { std::scoped_lock l(m_); throw Ex{n_}; } };
int main() { auto m = std::make_shared<M>(); std::jthread t([m] { try { if (m) m->go(); } catch (const Ex& e) { *e.n = 1; } }); try { if (m) m->go(); } catch (const Ex& e) { *e.n = 2; } }
