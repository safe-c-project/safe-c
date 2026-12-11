// expect: a field holding a raw pointer, reference or view
// A view four containers down is still found (#174).
#include <map>
#include <string>
#include <string_view>
#include <vector>

struct BadNestedView {
  std::map<std::string, std::vector<std::vector<std::string_view>>> views;
};

int main() {
  BadNestedView b;
  return static_cast<int>(b.views.size());
}
