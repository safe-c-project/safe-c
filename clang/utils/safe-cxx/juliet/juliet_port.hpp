// Included by every ported Juliet C++ case (see port.ts). Everything here that
// is not '__unsafe' is checked Safe C++ and contains no explicit bounds tests:
// an out-of-range index reaches the container or span as the case computed it.
#pragma once
#include <array>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <list>
#include <map>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <std_testcase.h>

#ifdef JULIET_PLAIN // the plain compiler: the ASan builds and the gate audit
#define __unsafe
#define JULIET_NULLABLE
#else
#define JULIET_NULLABLE _Nullable
#endif

namespace juliet {

// The suite's element types again, here because a class from a system header is
// not callable from checked code (even its copy assignment).
class TwoIntsClass {
public:
  int intOne = 0;
  int intTwo = 0;
};
struct twoIntsStruct {
  int intOne = 0;
  int intTwo = 0;
};

// ---- the harness's own edges: Juliet's support library, trusted ----
__unsafe inline void printLine(const char *s) { ::printLine(s); }
__unsafe inline void printWLine(const wchar_t *s) { ::printWLine(s); }
__unsafe inline void printStr(const std::string &s) { ::printLine(s.c_str()); }
__unsafe inline void printStr(const std::wstring &s) { ::printWLine(s.c_str()); }
__unsafe inline void printIntLine(int v) { ::printIntLine(v); }
__unsafe inline void printShortLine(short v) { ::printShortLine(v); }
__unsafe inline void printLongLine(long v) { ::printLongLine(v); }
__unsafe inline void printLongLongLine(int64_t v) { ::printLongLongLine(v); }
__unsafe inline void printSizeTLine(size_t v) { ::printSizeTLine(v); }
__unsafe inline void printUnsignedLine(unsigned v) { ::printUnsignedLine(v); }
__unsafe inline void printDoubleLine(double v) { ::printDoubleLine(v); }
__unsafe inline void printHexCharLine(char v) { ::printHexCharLine(v); }
__unsafe inline void printWcharLine(wchar_t v) { ::printWcharLine(v); }
__unsafe inline void printStructLine(const twoIntsStruct &s) { ::twoIntsStruct t = {s.intOne, s.intTwo}; ::printStructLine(&t); }
__unsafe inline int globalReturnsTrue() { return ::globalReturnsTrue(); }
__unsafe inline int globalReturnsFalse() { return ::globalReturnsFalse(); }
__unsafe inline int globalReturnsTrueOrFalse() { return ::globalReturnsTrueOrFalse(); }
__unsafe inline int gTrue() { return ::globalTrue; }
__unsafe inline int gFalse() { return ::globalFalse; }
__unsafe inline int gFive() { return ::globalFive; }
__unsafe inline int rand() { return std::rand(); } // juliet_rand.c defines rand()
// RAND32() of std_testcase.h, on unsigned arithmetic throughout
inline int rand32() {
  const bool odd = (juliet::rand() & 1) != 0;
  const unsigned a = static_cast<unsigned>(juliet::rand()), b = static_cast<unsigned>(juliet::rand()), c = static_cast<unsigned>(juliet::rand());
  const unsigned r = (a << 30) ^ (b << 15) ^ c;
  return static_cast<int>(odd ? r : 0u - r - 1u);
}
__unsafe inline bool scanInt(int &v) { return std::scanf("%d", &v) == 1; }
__unsafe inline int getChar() { return std::getchar(); }
// '&x' for a local: Safe C++ has no address-of, so the borrow is spelled here
// and tied to its argument.
template <class T> __unsafe T *addr(T &x [[clang::lifetimebound]]) { return &x; }

struct Free {
  __unsafe void operator()(void *p) const { std::free(p); }
};
// CWE 690: an allocation that fails, every time, and says so only by its value.
template <class T> __unsafe std::unique_ptr<T> JULIET_NULLABLE failAlloc() { return nullptr; }
template <class T> using FreeBox = std::unique_ptr<T, Free>;
template <class T> __unsafe FreeBox<T> makeFree(std::size_t bytes) {
  return FreeBox<T>(static_cast<T *>(std::calloc(1, bytes)));
}
template <class T, class C> __unsafe FreeBox<T> dupFree(const C &s) {
  T *p = static_cast<T *>(std::calloc(s.size(), sizeof(T)));
  for (std::size_t i = 0; i < s.size(); ++i) p[i] = s[i];
  return FreeBox<T>(p);
}

// ---- checked ----
// 'delete p', 'delete [] p' and 'free(p)': the owner is moved
// here and released when the call ends, as Rust's drop() does.
template <class T> void release(T owner) {}

template <class T> std::vector<T> alloc(std::size_t bytes) { return std::vector<T>(bytes / sizeof(T)); }


template <std::size_t N> std::array<char, N> lit(std::string_view s) {
  std::array<char, N> a{};
  for (std::size_t i = 0; i < s.size(); ++i) a[i] = s[i];
  return a;
}
template <std::size_t N> std::array<wchar_t, N> lit(std::wstring_view s) {
  std::array<wchar_t, N> a{};
  for (std::size_t i = 0; i < s.size(); ++i) a[i] = s[i];
  return a;
}

// 'buffer + k': a span cannot start before its buffer, so a negative k becomes
// an offset past the end, as the pointer arithmetic does modulo 2^64.
template <class T, class C> std::span<T> offset(C &c [[clang::lifetimebound]], long k) {
  return std::span<T>(c).subspan(static_cast<std::size_t>(k));
}

template <class C> std::size_t strlen(const C &s) {
  std::size_t n = 0;
  while (s[n] != 0) ++n;
  return n;
}

// Two ways to spell a block copy, so both checks are exercised: a subspan of
// the length asked for, and an index loop.
template <class D, class S> void memcpy(D &d, const S &s, std::size_t bytes) {
  const std::size_t n = bytes / sizeof(d[0]);
  auto to = std::span(d).first(n);
  auto from = std::span(s).first(n);
  for (std::size_t i = 0; i < n; ++i) to[i] = from[i];
}
template <class D, class S> void memmove(D &d, const S &s, std::size_t bytes) {
  const std::size_t n = bytes / sizeof(d[0]);
  for (std::size_t i = 0; i < n; ++i) d[i] = s[i];
}
template <class D> void memset(D &d, char c, std::size_t n) {
  static_assert(sizeof(d[0]) == 1);
  for (std::size_t i = 0; i < n; ++i) d[i] = c;
}
template <class D> void wmemset(D &d, wchar_t c, std::size_t n) {
  for (std::size_t i = 0; i < n; ++i) d[i] = c;
}

template <class D, class S> void strcpy(D &d, const S &s) {
  std::size_t i = 0;
  for (; s[i] != 0; ++i) d[i] = s[i];
  d[i] = 0;
}
template <class D, class S> void strncpy(D &d, const S &s, std::size_t n) {
  std::size_t i = 0;
  for (; i < n && s[i] != 0; ++i) d[i] = s[i];
  for (; i < n; ++i) d[i] = 0;
}
template <class D, class S> void strcat(D &d, const S &s) {
  std::size_t e = juliet::strlen(d), i = 0;
  for (; s[i] != 0; ++i) d[e + i] = s[i];
  d[e + i] = 0;
}
template <class D, class S> void strncat(D &d, const S &s, std::size_t n) {
  std::size_t e = juliet::strlen(d), i = 0;
  for (; i < n && s[i] != 0; ++i) d[e + i] = s[i];
  d[e + i] = 0;
}
// snprintf(d, n, "%s", s)
template <class D, class S> void snprintf(D &d, std::size_t n, const S &s) {
  std::size_t i = 0;
  for (; i + 1 < n && s[i] != 0; ++i) d[i] = s[i];
  d[i] = 0;
}

template <class C> void printBuf(const C &s) {
  std::string t;
  for (std::size_t i = 0; s[i] != 0; ++i) t.push_back(s[i]);
  juliet::printStr(t);
}
template <class C> void printWBuf(const C &s) {
  std::wstring t;
  for (std::size_t i = 0; s[i] != 0; ++i) t.push_back(s[i]);
  juliet::printStr(t);
}

template <class D> bool fgets(D &d, std::size_t n) {
  std::size_t i = 0;
  while (i + 1 < n) {
    int c = juliet::getChar();
    if (c == EOF) break;
    d[i] = static_cast<char>(c);
    ++i;
    if (c == '\n') break;
  }
  d[i] = 0;
  return i > 0;
}
template <class C> int atoi(const C &s) {
  std::size_t i = 0;
  const bool neg = s[0] == '-';
  if (neg) ++i;
  int v = 0;
  for (; s[i] >= '0' && s[i] <= '9'; ++i) v = v * 10 + (s[i] - '0');
  return neg ? -v : v;
}

} // namespace juliet

#define TwoIntsClass juliet::TwoIntsClass
#define twoIntsStruct juliet::twoIntsStruct
