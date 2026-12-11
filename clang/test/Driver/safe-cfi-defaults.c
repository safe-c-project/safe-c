// Safe C and Safe C++ turn on return-address signing and branch targets
// (aarch64 Linux) and CET (x86-64 Linux) unless the command line says
// otherwise.
// RUN: %clang -### --target=aarch64-linux-gnu -fsafe-c -c %s 2>&1 | FileCheck --check-prefix=A64 %s
// RUN: %clang -### --target=aarch64-linux-gnu -fsafe-cxx -x c++ -c %s 2>&1 | FileCheck --check-prefix=A64 %s
// RUN: %clang -### --target=x86_64-linux-gnu -fsafe-c -c %s 2>&1 | FileCheck --check-prefix=X86 %s
// RUN: %clang -### --target=aarch64-linux-gnu -c %s 2>&1 | FileCheck --check-prefix=OFF %s
// RUN: %clang -### --target=x86_64-linux-gnu -c %s 2>&1 | FileCheck --check-prefix=OFF %s
// RUN: %clang -### --target=aarch64-linux-gnu -fsafe-c -mbranch-protection=none -c %s 2>&1 | FileCheck --check-prefix=NONE %s
// RUN: %clang -### --target=x86_64-linux-gnu -fsafe-c -fcf-protection=none -c %s 2>&1 | FileCheck --check-prefix=X86NONE %s

// A64: "-msign-return-address=non-leaf"
// A64-SAME: "-mbranch-target-enforce"
// X86: "-fcf-protection=full"
// OFF-NOT: "-msign-return-address=non-leaf"
// OFF-NOT: "-fcf-protection=full"
// NONE: "-msign-return-address=none"
// NONE-NOT: "-mbranch-target-enforce"
// X86NONE: "-fcf-protection=none"
