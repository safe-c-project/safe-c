// expect: a global standard stream
#include <thread>
#include <memory>
#include <mutex>
#include <atomic>
#include <vector>
#include <iostream>
#include <string>
#include <utility>
#include <initializer_list>
int main() {
  {
    std::jthread t([]() { for (int i = 1; i < 2000000; i += 7) std::cout.iword(i) = i; });
    long& r = std::cout.iword(0); volatile int sp = 0; for (int k = 0; k < 200000; k++) sp = sp + 1;
    for (int i = 0; i < 1000; i++) r += 1;
  }
  return 0;
}
