// safe::guarded<T> (safe-cxx-std) shared by threads through std::shared_ptr:
// a guarded of a Send type is Sync (safecxx-std.apinotes). Each std::jthread
// owns its own unique_fd too: a unique_fd may move to another thread.
// run:
#include <sys/socket.h>
#include <safe/fd.hpp>
#include <safe/guarded.hpp>
#include <memory>
#include <string>
#include <thread>
#include <utility>
#include <vector>

int main() {
  auto log = std::make_shared<safe::guarded<std::vector<std::string>>>();
  auto total = std::make_shared<safe::guarded<long>>(0L);
  {
    std::vector<std::jthread> workers;
    for (int t = 0; t < 4; ++t) {
      safe::unique_fd fd = safe::socket(AF_INET, SOCK_STREAM, 0).value();
      workers.emplace_back([log, total, t, fd = std::move(fd)] {
        for (int i = 0; i < 1000; ++i) {
          auto l = total->lock();
          l.get() += 1;
        }
        auto l = log->lock();
        l.get().push_back(std::to_string(t) + (fd.valid() ? " ok" : " no fd"));
      });
    }
  }
  return total->lock().get() == 4000 && log->lock().get().size() == 4 ? 0 : 1;
}
