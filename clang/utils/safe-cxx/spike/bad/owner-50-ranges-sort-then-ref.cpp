// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): ranges sort then ref.
#include <ownvec.h>
#include <algorithm>
int main() { ownvec<int> v; v.push_back(2); v.push_back(1); int &r = v[0]; v.resize(100); std::ranges::sort(v); return r; }
