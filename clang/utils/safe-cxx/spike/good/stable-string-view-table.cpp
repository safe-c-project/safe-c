// A constexpr table of string_views over literals.
#include <cstdio>
#include <string_view>
constexpr std::string_view names[] = {"alpha", "beta"};
int main(int argc, char**) { std::printf("%zu\n", names[argc].size()); }
