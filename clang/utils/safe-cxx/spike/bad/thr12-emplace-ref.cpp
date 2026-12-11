// expect: a thread given something it does not own
#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>
int main() { int x = 0; std::vector<std::jthread> ts; ts.emplace_back([&x] { ++x; }); ++x; }
