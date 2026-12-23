// expect: is handed to a thread that does not own it
// A std::unique_ptr<Task> may hold a Task whose fields share memory with this thread.
#include <memory>
#include <thread>
struct Task { virtual ~Task() = default; virtual void run() {} };
struct Counts : Task { std::shared_ptr<int> _Nullable n; void run() override { if (n) *n += 1; } };
int main() {
  auto n = std::make_shared<int>(0);
  auto c = std::make_unique<Counts>();
  c->n = n;
  std::unique_ptr<Task> t = std::move(c);
  std::jthread th([t = std::move(t)]() mutable { t->run(); });
  *n = 7;
}
