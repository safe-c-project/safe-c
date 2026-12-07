// expect: a thread given something it does not own
#include <thread>
#include <memory>
#include <tuple>
#include <vector>
#include <array>
#include <utility>
#include <map>
struct S { std::tuple<std::shared_ptr<int>> p; };
int main() {
  S s{std::make_shared<int>(0)};
  std::jthread a([s] { for (int i = 0; i < 1000; i++) *std::get<0>(s.p) += 1; });
  std::jthread b([s] { for (int i = 0; i < 1000; i++) *std::get<0>(s.p) += 1; });
}
