// expect: a raw pointer handed to std::unique_ptr
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
void f(std::unique_ptr<int> &a) { std::unique_ptr<int> b(a.get()); }
