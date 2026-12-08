// A float out of an integer's range is undefined when converted, and libc++
// converts in its own headers (std::chrono::floor<seconds> of a
// duration<double>{1e30}), where the checker has no rule. Safe C++ saturates,
// as Safe C and Rust's 'as' do, at every optimization level.
// RUN: %clang_cc1 -triple arm64-apple-macosx -fsafe-cxx -O0 -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple arm64-apple-macosx -fsafe-cxx -O2 -disable-llvm-passes -emit-llvm -o - %s | FileCheck %s
unsigned short narrow(float f) { return static_cast<unsigned short>(f); }
long long to_ll(double d) { return static_cast<long long>(d); }
// CHECK-LABEL: define {{.*}}@_Z6narrowf(
// CHECK: call i16 @llvm.fptoui.sat.i16.f32(
// CHECK-NOT: = fptoui
// CHECK-LABEL: define {{.*}}@_Z5to_lld(
// CHECK: call i64 @llvm.fptosi.sat.i64.f64(
// CHECK-NOT: = fptosi
