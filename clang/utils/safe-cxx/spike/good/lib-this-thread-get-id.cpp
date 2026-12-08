// std::this_thread::get_id returns a std::thread::id value (#180).
// run:
#include <cstdlib>
#include <thread>

bool is_same_thread(std::thread::id expected) {
  return std::this_thread::get_id() == expected;
}

int main() {
  const std::thread::id me = std::this_thread::get_id();
  {
    std::jthread t([me] {
      if (is_same_thread(me))
        std::abort();
    });
  }
  return is_same_thread(me) ? 0 : 1;
}
