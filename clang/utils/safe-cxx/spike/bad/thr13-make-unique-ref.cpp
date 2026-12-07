// expect: a thread given something it does not own
#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>
int main() { int x = 0; auto t = std::make_unique<std::jthread>([&x] { ++x; }); ++x; }
