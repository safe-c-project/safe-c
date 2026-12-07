// expect: 'a' points into 'v', which a later call may move or free before 'a' is used
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): lambda pushes.
#include <ownvec.h>
int main() { ownvec<int> v; v.push_back(1); auto grow = [&] { for (int i = 0; i < 64; ++i) v.push_back(i); }; int &a = v[0]; grow(); return a; }
