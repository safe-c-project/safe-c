// Both files see the same declarations, contracts and inline bodies.
#pragma once
#include <string_view>
std::string_view first_word(std::string_view s [[clang::lifetimebound]]);
extern const int limit;
inline int twice(int x) { return x * 2; }
