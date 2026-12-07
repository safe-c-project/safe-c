// expect: a thread given something it does not own
#include <thread>
#include <memory>
#include <mutex>
#include <optional>
#include <tuple>
#include <vector>
#include <variant>
#include <array>
#include <utility>
int main() {
  auto t = std::make_tuple(std::make_shared<int>(0));
  std::jthread a([t] { for (int i = 0; i < 1000; i++) *std::get<0>(t) += 1; });
  std::jthread b([t] { for (int i = 0; i < 1000; i++) *std::get<0>(t) += 1; });
}
