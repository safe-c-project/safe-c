// The elements of a range designator share one initializer. Its bounds check was
// built once for each element, on top of the last one, and code generation
// crashed.
// RUN: %clang_cc1 -triple arm64-apple-macosx13 -O0 -fbounds-safety -emit-llvm %s -o - | FileCheck %s
#include <ptrcheck.h>
struct s { int n; const int *__counted_by(n) p; };
struct outer { struct s in[2]; };
static const int A[1], B[9];
void use(struct s *__counted_by(4));
void use_outer(struct outer *__counted_by(2));

// One check for each element.
// CHECK-LABEL: @f(
// CHECK-COUNT-4: call void @llvm.ubsantrap(
// CHECK: call void @use(
void f(void) {
  struct s y[4] = {[0 ... 3] = {1, A}, [1] = {9, B}};
  use(y);
}

// CHECK-LABEL: @nested(
// CHECK: call void @use_outer(
void nested(void) {
  struct outer y[2] = {[0 ... 1] = {.in = {[0 ... 1] = {1, A}}}};
  use_outer(y);
}
