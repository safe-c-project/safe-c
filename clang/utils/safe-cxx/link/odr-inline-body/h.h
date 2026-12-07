#pragma once
#include <vector>
inline const int &pick(const int &a, const int &b) {
#ifdef PICK_B
  return b;
#else
  return a;
#endif
}
