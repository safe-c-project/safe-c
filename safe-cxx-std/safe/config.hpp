// Macros the safe-cxx-std headers share. The headers are plain C++23: under
// -fsafe-cxx (safec++) they are system headers whose code is trusted, and
// these macros carry what the checker needs; any other compiler sees nothing.
#pragma once

#if __cplusplus < 202302L
#error "safe-cxx-std needs C++23 (-std=c++23): it returns std::expected"
#endif

// SAFE_CXX_VOUCHED marks a function or class whose body is trusted and that
// checked code may call: the reviewer of this header vouches for it, as for
// an __unsafe function in a checked file. It must be on the first declaration.
#ifdef __SAFE_CXX__
#define SAFE_CXX_VOUCHED __unsafe
#else
#define SAFE_CXX_VOUCHED
#endif

// What a result borrows, and which classes own what they hold. Clang reads
// these without -fsafe-cxx too; other compilers would warn about the
// unknown attribute namespace, so they see nothing.
#ifdef __clang__
#define SAFE_CXX_LIFETIMEBOUND [[clang::lifetimebound]]
#define SAFE_CXX_OWNER [[gsl::Owner]]
#else
#define SAFE_CXX_LIFETIMEBOUND
#define SAFE_CXX_OWNER
#endif

// Named lifetime contracts (safe-cxx.md): which borrow a result or a field
// carries. Only Safe C++'s clang has them.
#if defined(__has_cpp_attribute) && __has_cpp_attribute(clang::lifetime_params)
#define SAFE_CXX_LIFETIME_PARAMS(...) [[clang::lifetime_params(__VA_ARGS__)]]
#define SAFE_CXX_LIFETIME(p) [[clang::lifetime(p)]]
#define SAFE_CXX_LIFETIMES(...) [[clang::lifetimes(__VA_ARGS__)]]
#else
#define SAFE_CXX_LIFETIME_PARAMS(...)
#define SAFE_CXX_LIFETIME(p)
#define SAFE_CXX_LIFETIMES(...)
#endif
