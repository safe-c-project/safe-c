// Safe C++ fixes libc++'s hardening mode at fast. The command line may raise it
// to extensive or debug, which only adds checks, and may not lower it.
// RUN: %clang_cc1 -fsafe-cxx -std=c++23 -E -dM %s | FileCheck %s --check-prefix=FAST
// RUN: %clang_cc1 -fsafe-cxx -std=c++23 -E -dM -D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_EXTENSIVE %s | FileCheck %s --check-prefix=EXTENSIVE
// RUN: %clang_cc1 -fsafe-cxx -std=c++23 -E -dM -D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_DEBUG %s | FileCheck %s --check-prefix=DEBUG
// RUN: not %clang_cc1 -fsafe-cxx -std=c++23 -fsyntax-only -D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_NONE %s 2>&1 | FileCheck %s --check-prefix=REFUSED
// RUN: not %clang_cc1 -fsafe-cxx -std=c++23 -fsyntax-only -D_LIBCPP_HARDENING_MODE=0 %s 2>&1 | FileCheck %s --check-prefix=REFUSED
// RUN: not %clang_cc1 -fsafe-cxx -std=c++23 -fsyntax-only -U_LIBCPP_HARDENING_MODE %s 2>&1 | FileCheck %s --check-prefix=REFUSED
// Raised and then lowered again, or raised and then undefined.
// RUN: not %clang_cc1 -fsafe-cxx -std=c++23 -fsyntax-only -D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_DEBUG -D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_NONE %s 2>&1 | FileCheck %s --check-prefix=REFUSED
// RUN: not %clang_cc1 -fsafe-cxx -std=c++23 -fsyntax-only -D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_DEBUG -U_LIBCPP_HARDENING_MODE %s 2>&1 | FileCheck %s --check-prefix=REFUSED
// A source file can't change the raised mode either.
// RUN: not %clang_cc1 -fsafe-cxx -std=c++23 -fsyntax-only -D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_EXTENSIVE -DLOWER %s 2>&1 | FileCheck %s --check-prefix=REFUSED

// FAST: #define _LIBCPP_HARDENING_MODE _LIBCPP_HARDENING_MODE_FAST
// EXTENSIVE: #define _LIBCPP_HARDENING_MODE _LIBCPP_HARDENING_MODE_EXTENSIVE
// DEBUG: #define _LIBCPP_HARDENING_MODE _LIBCPP_HARDENING_MODE_DEBUG
// REFUSED: error: macro '_LIBCPP_HARDENING_MODE' has been marked as final

#ifdef LOWER
#undef _LIBCPP_HARDENING_MODE
#endif
