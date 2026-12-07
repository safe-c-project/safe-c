// expect: a call that may change memory a borrow still in use points into
#include <string>
#include <string_view>
#include <vector>
struct S { std::vector<int> v; int go() { auto f = [this] { v.push_back(1); }; int& r = v.at(0); f(); return r; } }; int main() { S s; s.v.push_back(1); return s.go(); }
