// expect: std::function::target
#include <any>
#include <functional>
#include <string>
#include <string_view>
#include <thread>
int f0() { return 1; } int main() { std::function<int()> f = f0; return f.target<int (*)()>() != nullptr; }
