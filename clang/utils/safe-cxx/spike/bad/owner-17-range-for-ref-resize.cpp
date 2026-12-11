// expect: 'x' points into 'v', which a later call may move or free before 'x' is used
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): range for ref resize.
#include <ownvec.h>
int main() { ownvec<int> v; v.push_back(1); int s = 0; for (int &x : v) { v.resize(64); s += x; } return s; }
