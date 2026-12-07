// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): element ref across std swap.
#include <ownvec.h>
#include <utility>
int main() { ownvec<int> w; w.push_back(5); int &r = w[0]; { ownvec<int> v; std::swap(v, w); } return r; }
