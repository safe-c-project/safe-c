// expect: a global standard stream
#include <thread>
#include <memory>
#include <mutex>
#include <atomic>
#include <vector>
#include <iostream>
#include <string>
#include <utility>
int main() {
  {
    std::jthread t([]() { for (int i = 0; i < 1000; i++) std::cout.precision(i); });
    for (int i = 0; i < 1000; i++) std::cout.precision(i + 1);
  }
  return 0;
}
