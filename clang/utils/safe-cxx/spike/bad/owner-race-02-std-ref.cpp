// expect: a thread given something it does not own
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): std ref.
#include <ownvec.h>
#include <functional>
#include <thread>
void grow(ownvec<int> &v) { for (int i = 0; i < 1000; ++i) v.push_back(i); }
int main() { ownvec<int> v; { std::jthread t(grow, std::ref(v)); grow(v); } return int(v.size() & 1); }
