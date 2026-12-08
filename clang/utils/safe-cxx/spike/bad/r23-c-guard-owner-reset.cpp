// expect: local variable 'p' is later invalidated
// r23: a safe::guard's destructor unlocks its guarded, so freeing the guarded while the guard lives is refused, as for std::unique_lock.
#include <memory>
#include <vector>
#include <safe/guarded.hpp>
int main() { auto p = std::make_unique<safe::guarded<std::vector<int>>>(std::vector<int>(4, 1)); auto l = p->lock(); p.reset(); return 0; }
