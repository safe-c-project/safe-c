#pragma once
#include <vector>
// not marked in any way
inline int *operator~(std::vector<int> &v) { return v.data() + v.size(); }
