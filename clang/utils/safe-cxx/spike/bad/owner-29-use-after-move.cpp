// expect: 'w' is used after it was moved from; assign it a new value first
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): use after move.
#include <ownvec.h>
#include <utility>
int main() { ownvec<int> w; w.push_back(5); ownvec<int> v = std::move(w); return w[0]; }
