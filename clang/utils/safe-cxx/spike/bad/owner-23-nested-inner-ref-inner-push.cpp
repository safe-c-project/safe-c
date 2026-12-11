// expect: 'x' points into 'g', which a later call may move or free before 'x' is used
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): nested inner ref inner push.
#include <ownvec.h>
int main() { ownvec<ownvec<int>> g; g.emplace_back().push_back(1); int &x = g[0][0]; for (int i = 0; i < 64; ++i) g[0].push_back(i); return x; }
