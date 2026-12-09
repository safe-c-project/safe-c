// -fsafe-cxx turns the nullability analysis on, without the nonnull default
// for raw pointers that -fsafe-c uses, and does not let it be turned off.

// RUN: %clang -### -fsafe-cxx -c %s 2>&1 | FileCheck %s --check-prefix=ON
// ON: "-fnullability-safety"
// ON-NOT: "-fnullability-default=

// RUN: not %clang -### -fsafe-cxx -fno-nullability-safety -c %s 2>&1 \
// RUN:   | FileCheck %s --check-prefix=WEAKEN
// WEAKEN: error: invalid argument '-fno-nullability-safety' not allowed with '-fsafe-cxx'

// RUN: %clang -### -c %s 2>&1 | FileCheck %s --check-prefix=OFF
// OFF-NOT: "-fnullability-safety"
