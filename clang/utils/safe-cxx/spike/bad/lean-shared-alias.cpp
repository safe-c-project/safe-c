// expect: changing an object shared through std::shared_ptr
#include <cstdio>
#include <memory>
#include <vector>
int main() {
  auto a = std::make_shared<std::vector<int>>(4, 1);
  auto b = a;
  int &y = (*a)[0];
  for (int i = 0; i < 100; i++)
    b->push_back(i);
  std::printf("%d\n", y);
}
