// expect: std::any::emplace
#include <any>
#include <functional>
#include <string>
#include <string_view>
#include <thread>
int main() { std::string t = "abc"; std::any a; a.emplace<std::string_view>(t); return 0; }
