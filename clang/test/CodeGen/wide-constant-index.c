// A constant index wider than 64 bits crashed the code that works out the
// element's alignment.
// RUN: %clang_cc1 -triple arm64-apple-macosx13 -emit-llvm %s -o - | FileCheck %s
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -emit-llvm %s -o - | FileCheck %s

// CHECK-LABEL: @index(
// CHECK: load i32, ptr %{{.*}}, align 4
int index(int *p) { return p[((unsigned __int128)1 << 64) + 4]; }

// CHECK-LABEL: @offset(
// CHECK: load i32, ptr %{{.*}}, align 4
int offset(int *p) { return *(p + (((__int128)1 << 64) + 4)); }

// CHECK-LABEL: @negative(
// CHECK: load i32, ptr %{{.*}}, align 4
int negative(int *p) { return *(p + -((__int128)1 << 70)); }
