// MinGW panics must use stderr, not printf's stdout.
// RUN: %clang -target x86_64-w64-mingw32 -fsafe-c -g -S -emit-llvm %s -o - | FileCheck %s

int get(const int *__counted_by(n) p, int n, int i) { return p[i]; }

// CHECK-LABEL: define linkonce_odr hidden void @__safec_panic_at
// CHECK: call ptr @__acrt_iob_func(i32 2)
// CHECK-COUNT-2: call i32 (ptr, ptr, ...) @fprintf
// CHECK: call void @llvm.trap()
// CHECK-NOT: @printf
// CHECK-NOT: @dprintf
