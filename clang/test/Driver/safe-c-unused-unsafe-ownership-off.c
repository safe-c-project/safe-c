// With ownership checking off, -Wunused-unsafe is off too: this '__unsafe' is
// needed as soon as ownership checking is on.
// RUN: %clang -fsafe-c -mllvm -safe-c-ownership=false -Wall -fsyntax-only -Werror %s
// RUN: not %clang -fsafe-c -mllvm -safe-c-ownership=false -Wunused-unsafe -fsyntax-only -Werror %s 2>&1 | FileCheck --check-prefix=ASKED %s
// RUN: %clang -fsafe-c -fsyntax-only -Werror -DBLOCK %s
// RUN: %clang -fsafe-c -mllvm -safe-c-ownership=false -fsyntax-only -Werror -DBLOCK %s
// RUN: not %clang -fsafe-c -fsyntax-only -Werror %s 2>&1 | FileCheck %s
// RUN: %clang -### -fsafe-c %s 2>&1 | FileCheck --check-prefix=ON %s
// ON-NOT: -Wno-unused-unsafe

// ASKED: contains nothing Safe C would reject
// CHECK: 'f' is '__unsafe', which turns off its ownership checks, but nothing in its body needs that
#ifdef BLOCK
int f(int *_Unchecked p) { __unsafe { return *p; } }
#else
__unsafe int f(int *_Unchecked p) { return *p; }
#endif
