// example: SCX0231
#include <vector>
int get(const std::vector<int> &v, unsigned i) {
  if (i >= v.size())
    return 0;
  return v[i];
}
