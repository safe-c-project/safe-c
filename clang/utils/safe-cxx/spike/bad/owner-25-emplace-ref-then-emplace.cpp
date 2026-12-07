// expect: 'a' points into 'v', which a later call may move or free before 'a' is used
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): emplace ref then emplace.
#include <ownvec.h>
int main() { ownvec<int> v; int &a = v.emplace_back(); for (int i = 0; i < 64; ++i) v.emplace_back(); return a; }
