// std::println, std::print and std::format: the format string is checked at
// compile time and print locks stdout, so threads may print.
#include <format>
#include <print>
#include <string>
#include <string_view>
#include <thread>

int main() {
  std::string s = "hi";
  std::string_view v = s;
  std::println("{} {} {}", s, v, 42);
  std::print("{:>5}\n", 3.5);
  std::string f = std::format("{}-{}", s, 7);
  std::println("{}", f);
  std::jthread a([] { std::println("a"); });
  std::jthread b([] { std::println("b"); });
}
