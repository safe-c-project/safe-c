// expect: an argument that overlaps a mutable reference argument
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): const ref param then mutate.
#include <ownvec.h>
int f(const ownvec<int> &c, ownvec<int> &m) { const int &a = c[0]; for (int i = 0; i < 64; ++i) m.push_back(i); return a; }
int main() { ownvec<int> v; v.push_back(1); return f(v, v); }
