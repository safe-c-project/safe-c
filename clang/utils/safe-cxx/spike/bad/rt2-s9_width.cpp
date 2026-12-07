// expect: a global standard stream
#include <thread>
#include <memory>
#include <mutex>
#include <atomic>
#include <vector>
#include <iostream>
#include <string>
#include <utility>
#include <deque>
#include <list>
#include <unordered_map>
int main() {
  {
    std::jthread t([]() { for (int i = 0; i < 1000; i++) std::cerr.fill('x'); });
    for (int i = 0; i < 1000; i++) std::cerr.width(i);
    for (int i = 0; i < 1000; i++) std::cerr.fill('y');
  }
  return 0;
}
