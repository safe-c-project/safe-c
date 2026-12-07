// expect: a static or global that holds a reference, pointer, view or iterator
// A const pointer still points at whatever its definition chose.
#include <string>
struct Registry { std::string name; };
extern Registry *const g_registry;
int main() { return static_cast<int>(g_registry->name.size()); }
