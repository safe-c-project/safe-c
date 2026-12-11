// Safe C: a <ctype.h> function's argument must be EOF or an unsigned char's
// value. glibc's isalpha indexes a table with whatever it gets (corpus i113:
// isalpha(10000000) reads far out of bounds), so the call traps first, on any
// libc.
// RUN: %clang_cc1 -triple aarch64-linux-gnu -fsafe-c -fbounds-safety -emit-llvm -o - %s | FileCheck %s
int isalpha(int);
int toupper(int);
// CHECK-LABEL: define {{.*}} @f(
// CHECK: add i32 %{{.*}}, 1
// CHECK: icmp ule i32 %{{.*}}, 256
// CHECK: br i1
// CHECK: call i32 @isalpha(
int f(int c) { return isalpha(c); }
// CHECK-LABEL: define {{.*}} @g(
// CHECK: icmp ule i32 %{{.*}}, 256
// CHECK: call i32 @toupper(
int g(int c) { return toupper(c); }
