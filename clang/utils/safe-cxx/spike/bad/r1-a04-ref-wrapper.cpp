// expect: std::reference_wrapper
#include <functional>
#include <optional>
#include <vector>
int main() {
  std::vector<int> v{1};
  std::optional<std::reference_wrapper<int>> o = std::ref(v[0]);
  v.resize(1000);
  o->get() = 3;
}
