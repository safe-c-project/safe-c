// Ask 7: an __unsafe function that returns a pointer into the storage a
// by-value view parameter points at has no annotation that says so.
// Without [[clang::lifetimebound]] it is refused ("returns a reference,
// pointer or view without saying what it borrows from"); with it on the view
// parameter, -Wreturn-stack-address fires as if the pointer pointed into the
// parameter object itself. RE2's BeginPtr/EndPtr (prog.h) hit this; they are
// now hidden from checked files instead.
// Expected: lifetimebound on a gsl::Pointer parameter means "borrows what the
// view borrows" (as for a returned view), with no stack-address warning.
// clang++ -std=c++20 -fsafe-cxx -fsyntax-only 07-pointer-into-viewed-param.cpp
#include <string_view>
// The caller side already borrows what the view borrows; the stock warning
// can now be silenced.
#pragma clang diagnostic ignored "-Wreturn-stack-address"

__unsafe const char *EndPtr(std::string_view s [[clang::lifetimebound]]) {
  return s.data() + s.size(); // warning: address of stack memory ... 's'
}

int main() {
  static const char kText[] = "abc";
  std::string_view v(kText, 3);
  return EndPtr(v) != nullptr ? 0 : 1;
}
