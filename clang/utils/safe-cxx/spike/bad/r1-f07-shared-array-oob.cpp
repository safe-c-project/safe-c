// expect: indexing a smart pointer to an array
#include <memory>
int main() {
  auto p = std::make_shared<int[]>(4);
  return p[10];
}
