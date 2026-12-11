// expect: a raw pointer from data(), begin() or end()
#include <algorithm>
#include <initializer_list>
#include <map>
#include <memory>
#include <string>
#include <vector>
int f(std::initializer_list<int> il) { return *il.end(); }
