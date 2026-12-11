// A standard library spelled unlike libc++: MSVC-style parameter names
// (_First, _Last, _Dest) and a ranges algorithm object of class _Sort_fn.
// The vector iterator is libc++'s bounded one, the only kind -fsafe-cxx
// treats as checked, so the errors below come from argument roles alone.
#pragma clang system_header
// Safe C++ refuses a standard library other than libc++ (its bounds checks
// come from libc++). This mock only tests how arguments are read, so it says
// it is libc++.
#define _LIBCPP_VERSION 210000

namespace std {
template <class P> struct __bounded_iter {
  using iterator_category = int;
  int &operator*() const;
  __bounded_iter &operator++();
};
template <class T> struct vector {
  using iterator = __bounded_iter<T *>;
  iterator begin();
  iterator end();
};
template <class _InIt, class _OutIt>
_OutIt copy(_InIt _First, _InIt _Last, _OutIt _Dest);
template <class _InIt1, class _InIt2>
bool equal(_InIt1 _First1, _InIt1 _Last1, _InIt2 _First2);
namespace ranges {
struct _Advance_fn {
  template <class _It, class _Se> void operator()(_It &_Where, _Se _Bound) const;
};
inline constexpr _Advance_fn advance{};
} // namespace ranges
} // namespace std
