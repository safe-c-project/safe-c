// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): free fn ref across push.
#include <ownvec.h>
int main() { ownvec<int> v; v.push_back(1); int &r = ownvec_first(v); for (int i = 0; i < 64; ++i) v.push_back(i); return r; }
