#include <vector>
extern "C" int peek(const std::vector<int> &v);
int main() {
  std::vector<int> v(4, 1);
  return peek(v);
}
