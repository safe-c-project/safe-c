// expect: a const view of a std::shared_ptr that has a mutable owner
#include <thread>
#include <memory>
#include <mutex>
#include <atomic>
#include <vector>
#include <iostream>
#include <string>
#include <utility>
int main() { auto sp = std::make_shared<int>(0);
  std::shared_ptr<int> c0 = sp;
  std::shared_ptr<const int> c;
  c = std::move(c0);
  {
    std::jthread t([c]() { volatile int x = *c; (void)x; });
    for (int i = 0; i < 1000; i++) *sp += 1;
  }
  return 0;
}
