// example: SCX0225
#include <vector>
int get(const std::vector<int> &v, unsigned i) {
  if (i >= 4)
    return 0;
  return v[i];
}
