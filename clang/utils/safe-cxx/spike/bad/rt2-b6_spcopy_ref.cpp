// expect: a const view of a std::shared_ptr that has a mutable owner
#include <thread>
#include <memory>
#include <mutex>
#include <atomic>
#include <vector>
#include <iostream>
#include <string>
#include <utility>
#include <unordered_map>
#include <map>
#include <set>
int main() {
  auto sp = std::make_shared<int>(0);
  auto sp2 = sp;
  std::shared_ptr<const int> c = std::move(sp2);
  {
    std::jthread t([c]() { for (int i = 0; i < 1000; i++) { volatile int x = *c; (void)x; } });
    for (int i = 0; i < 1000; i++) *sp += 1;
  }
  return 0;
}
