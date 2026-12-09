// Safe C and Safe C++ do not assume a side-effect-free loop ends, and code the
// optimizer proves unreachable traps: otherwise 'while (i);' compiles to an
// empty function and the program runs into the code placed after it.
// RUN: %clang -### -fsafe-c -c %s 2>&1 | FileCheck %s --check-prefix=SAFE
// RUN: %clang -### -fsafe-cxx -x c++ -c %s 2>&1 | FileCheck %s --check-prefix=SAFE
// SAFE: "-fno-finite-loops"
// SAFE-SAME: "-mllvm" "-trap-unreachable"
// RUN: %clang -### -c %s 2>&1 | FileCheck %s --check-prefix=PLAIN
// PLAIN-NOT: "-fno-finite-loops"
// PLAIN-NOT: "-trap-unreachable"
