#pragma once
#ifndef __SAFE_CXX__
#define __unsafe
#endif
#include <vector>
__unsafe inline int *vec_end(std::vector<int> &v) { return v.data() + v.size(); }
