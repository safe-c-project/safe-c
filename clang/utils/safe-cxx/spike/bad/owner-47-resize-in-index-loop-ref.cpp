// expect: 'x' points into 'v', which a later call may move or free before 'x' is used
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): resize in index loop ref.
#include <ownvec.h>
int main() { ownvec<int> v; v.push_back(1); int s = 0; int &x = v[0]; for (unsigned i = 0; i < 2; ++i) { v.resize(64 * (i + 1)); s += x; } return s; }
