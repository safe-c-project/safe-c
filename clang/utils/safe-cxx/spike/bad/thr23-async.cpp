// expect: std::future
#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>
#include <future>
int main() { int x = 0; auto f = std::async([&x] { ++x; }); }
