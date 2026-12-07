// expect: 'get' points into 'v', which a later call may move or free before 'get' is used
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): lambda captures element.
#include <ownvec.h>
int main() { ownvec<int> v; v.push_back(1); int &a = v[0]; auto get = [&a] { return a; }; for (int i = 0; i < 64; ++i) v.push_back(i); return get(); }
