// At -O0 Safe C promotes the wide pointer temporaries of its bounds checks to
// SSA values. With -g, a variable the debugger can see keeps its stack slot,
// even an unused one.
// RUN: %clang_cc1 -triple arm64-apple-macosx -O0 -emit-llvm -o - -fsafe-c -fbounds-safety %s \
// RUN:   | FileCheck %s --check-prefixes=CHECK,NODBG
// RUN: %clang_cc1 -triple arm64-apple-macosx -O0 -emit-llvm -o - -fsafe-c -fbounds-safety \
// RUN:   -debug-info-kind=limited %s | FileCheck %s --check-prefixes=CHECK,DBG
// Plain -fbounds-safety keeps upstream's -O0 output.
// RUN: %clang_cc1 -triple arm64-apple-macosx -O0 -emit-llvm -o - -fbounds-safety %s \
// RUN:   | FileCheck %s --check-prefix=UPSTREAM

#include <ptrcheck.h>

int at(int *__bidi_indexable p, int i) {
  int arr[4] = {1, 2, 3, 4};
  int *__bidi_indexable q = arr;
  int spare = 0;
  return p[i] + q[1];
}
// CHECK-LABEL: define {{.*}} @at(
// NODBG-NOT: %i.addr = alloca
// NODBG-NOT: %q = alloca
// NODBG-NOT: %spare = alloca
// NODBG-NOT: %agg-temp{{[0-9]+}} = alloca
// DBG-DAG: %i.addr = alloca i32
// DBG-DAG: %q = alloca %"__bounds_safety::wide_ptr.bidi_indexable"
// DBG-DAG: %spare = alloca i32
// DBG-DAG: #dbg_declare(ptr %i.addr, [[IVAR:![0-9]+]]
// DBG-DAG: #dbg_declare(ptr %q, [[QVAR:![0-9]+]]
// DBG-DAG: #dbg_declare(ptr %spare, [[SVAR:![0-9]+]]
// The checks on p[i] and q[1] stay.
// CHECK: safec.panic:
// CHECK: call void @__safec_panic_at(
// CHECK: }

// UPSTREAM-LABEL: define {{.*}} @at(
// UPSTREAM-DAG: %i.addr = alloca
// UPSTREAM-DAG: %q = alloca
// UPSTREAM-DAG: %agg-temp5 = alloca

// DBG-DAG: [[IVAR]] = !DILocalVariable(name: "i"
// DBG-DAG: [[QVAR]] = !DILocalVariable(name: "q"
// DBG-DAG: [[SVAR]] = !DILocalVariable(name: "spare"
