// expect: [SCX0231]
// example: SCX0231
#include <safec.h>
#include <vector>
int get(const std::vector<int> &v, unsigned i) _Pre(i < 4) {
  return v[i];
}
