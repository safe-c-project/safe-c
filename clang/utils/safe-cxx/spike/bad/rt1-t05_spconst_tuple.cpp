// expect: a thread given something it does not own
#include <thread>
#include <memory>
#include <tuple>
#include <vector>
#include <array>
#include <utility>
#include <map>
int main() {
  auto p = std::make_shared<const std::tuple<std::shared_ptr<int>>>(std::make_shared<int>(0));
  std::jthread a([p] { for (int i = 0; i < 1000; i++) *std::get<0>(*p) += 1; });
  std::jthread b([p] { for (int i = 0; i < 1000; i++) *std::get<0>(*p) += 1; });
}
