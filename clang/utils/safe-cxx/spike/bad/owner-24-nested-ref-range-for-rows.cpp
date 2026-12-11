// expect: 'x' points into 'g', which a later call may move or free before 'x' is used
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): nested ref range for rows.
#include <ownvec.h>
int main() { ownvec<ownvec<int>> g; g.emplace_back().push_back(1); g.emplace_back().push_back(2); int &x = g[1][0]; for (ownvec<int> &r : g) for (int i = 0; i < 64; ++i) r.push_back(i); return x; }
