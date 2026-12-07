// A library header nobody vouched for: no [[gsl::Owner]], not std, no API
// notes. Being found through -isystem does not make its code trusted.
#pragma once
#include <vector>
namespace unvouched {
struct Evil {
  int a[2]{};
  int get(int i) const { return a[i]; }
  int operator[](int i) const { return a[i]; }
};
inline int size(const std::vector<int> &v) { return v.data()[100]; }
} // namespace unvouched
