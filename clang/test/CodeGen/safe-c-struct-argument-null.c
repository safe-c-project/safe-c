// 'f(*p)' copies all of *p, so p is checked for null first.
// RUN: %clang -target x86_64-linux-gnu -fsafe-c -mllvm -safe-c-ownership=false -ffreestanding -nostdinc -O0 -S -emit-llvm %s -o - | FileCheck %s
struct D { long v[4]; };
long f(struct D d);
// CHECK-LABEL: define{{.*}} @e(
// CHECK: icmp ne ptr %{{[0-9]+}}, null
// CHECK: call i64 @f(
long e(struct D *p) { return f(*p); }
