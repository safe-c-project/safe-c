// expect: local variable 'p' is later invalidated
// r23: the last shared_ptr to a guarded let go while its guard lives.
#include <memory>
#include <safe/guarded.hpp>
int main() { auto p = std::make_shared<safe::guarded<int>>(1); auto l = p->lock(); p.reset(); return 0; }
