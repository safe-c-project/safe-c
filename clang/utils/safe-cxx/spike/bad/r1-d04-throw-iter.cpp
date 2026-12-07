// expect: throwing a reference, pointer, view or iterator
#include <vector>
int main() {
  try {
    std::vector<int> v{1, 2};
    throw v.begin();
  } catch (std::vector<int>::iterator it) {
    return *it;
  }
}
