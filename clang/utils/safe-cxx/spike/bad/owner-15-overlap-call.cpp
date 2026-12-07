// expect: an argument that overlaps a mutable reference argument
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): overlap call.
#include <ownvec.h>
void g(ownvec<int> &v, int &x) { for (int i = 0; i < 64; ++i) v.push_back(i); x++; }
int main() { ownvec<int> v; v.push_back(1); g(v, v[0]); return v[0]; }
