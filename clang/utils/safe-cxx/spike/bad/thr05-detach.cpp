// expect: detaching a thread
#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>
int main() { std::vector<int> v; std::jthread t([w = std::move(v)] {}); t.detach(); }
