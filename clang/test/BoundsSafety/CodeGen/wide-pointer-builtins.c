// RUN: %clang_cc1 -O0 -triple x86_64 -fbounds-safety -Wno-int-conversion -emit-llvm %s -o - | FileCheck %s
// RUN: not %clang_cc1 -O0 -triple x86_64 -fbounds-safety -Wno-int-conversion -emit-llvm -DALIGN %s -o /dev/null 2>&1 | FileCheck %s --check-prefix=ALIGN

#include <ptrcheck.h>

// A builtin that returns a pointer with bounds has to fill in all of it: the address, the upper and the lower bound.

// CHECK-LABEL: define {{.*}}@init_addressof(
// CHECK: %[[X:.*]] = alloca i32
// CHECK: %[[P:.*]] = alloca %"__bounds_safety::wide_ptr.bidi_indexable"
// CHECK: %[[UP:.*]] = getelementptr {{.*}}, ptr %[[X]], i64 {{1|4}}
// CHECK: store ptr %[[X]], ptr
// CHECK: store ptr %[[UP]], ptr
// CHECK: store ptr %[[X]], ptr
int init_addressof(void) {
  int x = 1;
  int *p = __builtin_addressof(x);
  return *p;
}

// CHECK-LABEL: define {{.*}}@assign_addressof(
// CHECK: %[[X:.*]] = alloca i32
// CHECK: %[[UP:.*]] = getelementptr {{.*}}, ptr %[[X]], i64 {{1|4}}
// CHECK: store ptr %[[UP]], ptr
int assign_addressof(void) {
  int x = 1;
  int *p;
  p = __builtin_addressof(x);
  return *p;
}

// CHECK-LABEL: define {{.*}}@launder(
// CHECK: %[[Q:.*]] = alloca %"__bounds_safety::wide_ptr.bidi_indexable"
// CHECK: %[[P:.*]] = alloca %"__bounds_safety::wide_ptr.bidi_indexable"
// CHECK: call void @llvm.memcpy{{.*}}(ptr {{.*}}%[[P]], ptr {{.*}}%[[Q]], i64 24
int launder(int *__bidi_indexable a) {
  int *q = a;
  int *p = __builtin_launder(q);
  return *p;
}

// An integer has no object: empty bounds, so using it traps.
// CHECK-LABEL: define {{.*}}@from_integer(
// CHECK: %[[I:.*]] = inttoptr i64 %{{.*}} to ptr
// CHECK: store ptr %[[I]], ptr
// CHECK: store ptr null, ptr
// CHECK: store ptr null, ptr
int from_integer(int c, int *__bidi_indexable q) {
  int *p = c ?: q;
  return *p;
}

#ifdef ALIGN
// ALIGN: error: cannot compile this alignment builtin on a pointer with bounds yet
int *__bidi_indexable align(int *__bidi_indexable q) { return __builtin_align_up(q, 8); }
#endif
