// expect: a static or global that holds a reference, pointer, view or iterator
// An extern reference may name an object that is gone.
#include <string>
extern const std::string &g_name;
int main() { return static_cast<int>(g_name.size()); }
