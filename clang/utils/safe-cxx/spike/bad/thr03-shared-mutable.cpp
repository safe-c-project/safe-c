// expect: changing an object shared through std::shared_ptr
#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>
int main() { auto p = std::make_shared<std::vector<int>>(); std::jthread t([p] { p->push_back(1); }); p->push_back(2); }
