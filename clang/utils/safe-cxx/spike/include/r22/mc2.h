#pragma once
#ifndef __SAFE_CXX__
#define __unsafe
#endif
#include <vector>
__unsafe inline std::vector<int> &registry() { static std::vector<int> v{1, 2, 3}; return v; }
