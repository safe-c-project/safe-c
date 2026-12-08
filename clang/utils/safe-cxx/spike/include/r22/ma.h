#pragma once
#ifndef __SAFE_CXX__
#define __unsafe
#endif
#include <vector>
class __unsafe Buf {
  std::vector<int> v_ = std::vector<int>(4);
public:
  int *end() { return v_.data() + v_.size(); }
};
