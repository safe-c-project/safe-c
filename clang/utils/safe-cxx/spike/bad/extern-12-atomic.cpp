// expect: a mutable global or static variable
// A global std::atomic is refused where it is defined, so its extern is too.
#include <atomic>
extern std::atomic<int> g_hits;
int main() { return g_hits.fetch_add(1); }
