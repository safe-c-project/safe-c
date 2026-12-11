// expect: format specifies type 'char *' but the argument has type 'int'
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
void f(int n) { std::printf("%s\n", n); }
