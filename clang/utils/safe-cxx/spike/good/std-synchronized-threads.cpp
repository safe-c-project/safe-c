// safe::synchronized<T> (safe-cxx-std) shared by threads as
// std::shared_ptr<const safe::synchronized<T>>: readers get const T&, the
// writer T&, each only while its guard holds the lock (#180).
// run:
#include <safe/synchronized.hpp>
#include <memory>
#include <string>
#include <thread>
#include <vector>

int main() {
  auto names = std::make_shared<const safe::synchronized<std::vector<std::string>>>();
  auto total = std::make_shared<const safe::synchronized<long>>(0L);
  {
    std::jthread writer([names, total] {
      for (int i = 0; i < 1000; ++i) {
        auto w = total->write();
        w.get() += 1;
      }
      auto w = names->write();
      w.get().push_back("writer");
    });
    std::jthread reader([names, total] {
      long last = 0;
      for (int i = 0; i < 1000; ++i) {
        auto r = total->read();
        if (r.get() < last)
          std::abort();
        last = r.get();
      }
      auto r = names->read();
      if (r.get().size() > 1)
        std::abort();
    });
  }
  return total->read().get() == 1000 && names->read().get().size() == 1 ? 0 : 1;
}
