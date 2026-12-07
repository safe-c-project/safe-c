// expect: a thread given something it does not own
#include <any>
#include <functional>
#include <string>
#include <string_view>
#include <thread>
int main() { std::any a = 1; std::jthread t([b = std::move(a)] { (void)b.has_value(); }); return 0; }
