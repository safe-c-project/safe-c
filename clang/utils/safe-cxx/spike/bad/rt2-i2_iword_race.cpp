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
    std::jthread t([]() { for (int i = 0; i < 1000; i++) std::cout.iword(0) += 1; });
    for (int i = 0; i < 1000; i++) std::cout.iword(0) += 1;
  }
  return 0;
}
