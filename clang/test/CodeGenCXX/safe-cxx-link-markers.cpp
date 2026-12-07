// RUN: %clang_cc1 -triple x86_64-linux-gnu -fsafe-cxx -std=c++20 -emit-llvm -o - %s | FileCheck %s

// A checked file defines a marker for each external function it defines, and
// references one for each function it only declares, unless that declaration
// is __unsafe (vouched for). Linking with a body built without -fsafe-cxx
// then fails on an undefined __safecxx_defined_without_safe_cxx symbol.

void elsewhere(int);
__unsafe void vouched(int);
static void internal_fn() {}

void defined_here(int x) {
  elsewhere(x);
  vouched(x);
  internal_fn();
}

// CHECK-DAG: @__safecxx_defined_without_safe_cxx._Z12defined_herei = weak_odr constant i8 0
// CHECK-DAG: @__safecxx_defined_without_safe_cxx._Z9elsewherei = external constant i8
// CHECK-NOT: __safecxx_defined_without_safe_cxx._Z7vouchedi
// CHECK-NOT: __safecxx_defined_without_safe_cxx.{{.*}}internal_fn
