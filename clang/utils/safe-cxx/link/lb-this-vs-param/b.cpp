#include <vector>
struct G {
  int k = 0;
  const int &get(const std::vector<int> &v [[clang::lifetimebound]]) const;
};
const int &G::get(const std::vector<int> &v) const { return v.at(0); }
