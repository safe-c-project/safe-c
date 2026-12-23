// Next to each r13- program in bad/, the everyday form that must stay accepted.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <iomanip>
#include <iterator>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>
enum class Color { Red, Green };
static int code(Color c) {
  switch (c) {
  case Color::Red: return 1;
  case Color::Green: return 2;
  }
}
struct Node { int n = 0; void reset() { n = 0; } int get() const { return n; } };
struct Job { std::chrono::seconds timeout{}; std::atomic<int> tries{0}; };
struct Final final { virtual ~Final() = default; int n = 1; };
struct Base { int k = 0; };
struct Derived : Base { std::string s; };
int main() {
  std::vector<Node> v(3);
  std::for_each(v.begin(), v.end(), [](Node &n) { n.reset(); });
  std::vector<int> out;
  std::ranges::transform(v, std::back_inserter(out), &Node::get);
  std::vector<std::string> names{"a"};
  bool has = std::find(names.begin(), names.end(), "a") != names.end();
  std::unordered_map<int, int> m;
  m.reserve(10);
  std::ostringstream os;
  os << std::setprecision(3) << 1.5 << has << m.size() << code(Color::Red);
  Job j;
  std::shared_ptr<const Base> b = std::make_shared<Derived>();
  std::jthread t([b] {});
  std::jthread u([f = std::make_unique<Final>()] {});
  try { throw std::runtime_error("x"); } catch (const std::exception &e) { os << e.what(); }
  return static_cast<int>(j.timeout.count());
}
