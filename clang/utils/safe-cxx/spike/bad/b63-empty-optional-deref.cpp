// expect: dereferencing 'o', which may be null here
#include <cstdio>
#include <optional>
#include <string_view>
#include <vector>
int main() {
  std::optional<int> o;
  std::printf("%d\n", *o);
}
