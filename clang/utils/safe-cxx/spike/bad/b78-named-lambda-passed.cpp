// expect: a variable whose type holds a borrow inside a class
#include <string>
#include <string_view>
#include <vector>
template <class F> void run(F f) { f(); } int main() { int x = 0; auto inc = [&x] { ++x; }; run(inc); return x; }
