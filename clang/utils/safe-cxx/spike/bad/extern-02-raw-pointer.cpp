// expect: a static or global that holds a reference, pointer, view or iterator
// An extern raw pointer may point at anything, freed or not.
#include <string>
#include <vector>
struct Registry { std::vector<std::string> names; };
extern Registry *g_registry;
int main() { return static_cast<int>(g_registry->names.size()); }
