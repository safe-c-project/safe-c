// expect: 'w' points into 'v', which a later call may move or free before 'w' is used
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): reference wrapper to element.
#include <ownvec.h>
#include <functional>
int main() { ownvec<int> v; v.push_back(1); std::reference_wrapper<int> w = v[0]; for (int i = 0; i < 64; ++i) v.push_back(i); return w.get(); }
