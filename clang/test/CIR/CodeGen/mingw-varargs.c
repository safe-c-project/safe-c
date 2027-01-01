// MinGW uses the Windows varargs null-pointer widening rules too.
// RUN: %clang_cc1 -triple x86_64-w64-mingw32 -fclangir -emit-llvm %s -o - | FileCheck %s

void f(const char *, ...);
void g(void) { f(0, 0); f(0, 1); }

// CHECK-LABEL: define dso_local void @g()
// CHECK: call void (ptr, ...) @f(ptr noundef null, i64 noundef 0)
// CHECK: call void (ptr, ...) @f(ptr noundef null, i32 noundef 1)
