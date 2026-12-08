#pragma once
#include <vector>
// not marked in any way
inline int *get(std::vector<int> &v) { return v.data() + v.size(); }
