// expect: returning a class that holds a reference, pointer, view or iterator
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): member pointer field.
#include <ownvec.h>
template <auto M> struct rob { friend auto field() { return M; } };
template struct rob<&ownvec<int>::n_>;
auto field();
int main() { ownvec<int> v; v.push_back(1); unsigned ownvec<int>::*p = field(); v.*p = 1000; return v[500]; }
