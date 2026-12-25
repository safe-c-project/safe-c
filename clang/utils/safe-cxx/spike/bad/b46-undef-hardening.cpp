// expect: macro '_LIBCPP_HARDENING_MODE' has been annotated as final and should not be undefi
#undef _LIBCPP_HARDENING_MODE
#define _LIBCPP_HARDENING_MODE _LIBCPP_HARDENING_MODE_NONE
#include <vector>
int f(int i) {
  std::vector<int> v{1};
  return v[i];
}
