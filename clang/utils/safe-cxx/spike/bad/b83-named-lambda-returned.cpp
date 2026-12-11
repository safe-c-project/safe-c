// expect: stack memory associated with local variable 'x' is returned
#include <string>
#include <string_view>
#include <vector>
auto make() { int x = 0; auto f = [&x] { return x; }; return f; } int main() { return make()(); }
