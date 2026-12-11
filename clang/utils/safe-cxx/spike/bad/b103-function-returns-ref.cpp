// expect: std::function returning a reference, pointer or view
#include <any>
#include <functional>
#include <string>
#include <string_view>
#include <thread>
int main() { std::function<const std::string &(const std::string &)> f; return 0; }
