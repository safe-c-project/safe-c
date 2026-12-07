// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): copy assign over.
#include <ownvec.h>
int main() { ownvec<int> v, w; v.push_back(1); for (int i = 0; i < 64; ++i) w.push_back(i); int &r = v[0]; v = w; v.resize(200); return r; }
