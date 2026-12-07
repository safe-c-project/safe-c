// expect: a variable whose type holds a borrow inside a class
#include <string>
#include <string_view>
#include <vector>
int main() { int x = 0; auto f = [&x] { ++x; }; auto g = f; g(); return x; }
