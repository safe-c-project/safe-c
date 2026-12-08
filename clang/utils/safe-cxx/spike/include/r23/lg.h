#pragma once
// r23: constant library globals that still lead to mutable state.
#include <functional>
#include <map>
#include <string>
#include <vector>
inline std::vector<int> *const g_vptr = new std::vector<int>(4, 1);
struct Holder { std::vector<int> *p; };
inline const Holder g_holder{new std::vector<int>(4, 1)};
inline const std::map<int, std::vector<int> *> g_map{{0, new std::vector<int>(4, 1)}};
inline const std::vector<std::vector<int> *> g_vecp{new std::vector<int>(4, 1)};
inline const std::function<std::vector<int> &()> g_fn = []() -> std::vector<int> & { static std::vector<int> v(4, 1); return v; };
struct Cfg { static inline std::vector<int> *const p = new std::vector<int>(4, 1); };
// Values only: usable from checked code.
inline const std::vector<int> g_table{1, 2, 3};
inline constexpr int k_n = 4;
struct Limits { int lo; int hi; std::string name; };
inline const Limits g_limits{1, 9, "lim"};
inline const std::map<int, std::string> g_names{{1, "one"}};
