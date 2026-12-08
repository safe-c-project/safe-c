// expect: a field holding a raw pointer, reference or view
// r23: a safe::guard field borrows its guarded like a std::unique_lock field; returning it outlives a local guarded.
#include <safe/guarded.hpp>
struct H { safe::guard<int> l; };
static H f() { safe::guarded<int> g(1); return H{g.lock()}; }
int main() { H h = f(); return *h.l; }
