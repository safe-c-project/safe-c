// expect: 's' points into 'v', which a later call may move or free before 's' is used
#include <span>
#include <stdexcept>
#include <vector>
void boom(int x) {
  if (x)
    throw std::runtime_error("x");
}
int main(int argc, char **) {
  std::vector<int> v{1, 2, 3};
  std::span<int> s = v;
  try {
    boom(argc);
  } catch (...) {
    v.clear();
    v.shrink_to_fit();
  }
  return s[0];
}
