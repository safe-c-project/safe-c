// C++23 (the spike's -std) keeps the temporaries of a range-for initializer alive for the loop (P2718), so this range-for over an element of a returned trusted container is safe; the C++20 form is refused.
#include <ownvec.h>
ownvec<ownvec<int>> make() { ownvec<ownvec<int>> g; g.emplace_back().push_back(1); return g; }
int main() { int s = 0; for (int x : make()[0]) s += x; return s; }
