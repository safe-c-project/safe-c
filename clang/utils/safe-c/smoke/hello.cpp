// Smoke test for a packaged safec++: builds and prints.
#include <cstdio>
#include <vector>

int main() {
  std::vector<int> v{1, 2};
  v.push_back(3);
  if (v.size() == 3)
    std::printf("hello, safe c++\n");
  return 0;
}
