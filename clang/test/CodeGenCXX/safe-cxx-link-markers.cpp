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

// CHECK-DAG: @__safecxx_defined_without_safe_cxx_or_differently._Z12defined_herei.{{[0-9A-F]+}} = weak_odr constant i8 0
// CHECK-DAG: @__safecxx_defined_without_safe_cxx_or_differently._Z9elsewherei.{{[0-9A-F]+}} = external constant i8
// CHECK-NOT: __safecxx_defined_without_safe_cxx_or_differently._Z7vouchedi
// CHECK-NOT: __safecxx_defined_without_safe_cxx.{{.*}}internal_fn

// An inline function's body hash, checked at startup against the one the
// linker kept, so two files with different bodies (a macro) stop the program.
inline int shared_inline(int x) { return x + 1; }
int use_inline(int x) { return shared_inline(x); }
// CHECK-DAG: @__safecxx_body._Z13shared_inlinei = weak_odr constant i64
// CHECK-DAG: define internal void @__safecxx_body_check()

// A variable defined here gets a marker; one only declared references one.
extern const int table_elsewhere;
extern const int table_here = 3;
int read_table() { return table_elsewhere + table_here; }
// CHECK-DAG: @__safecxx_defined_without_safe_cxx_or_differently.table_here.{{[0-9A-F]+}} = weak_odr constant i8 0
// CHECK-DAG: @__safecxx_defined_without_safe_cxx_or_differently.table_elsewhere.{{[0-9A-F]+}} = external constant i8
