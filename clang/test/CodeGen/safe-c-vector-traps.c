// An undefined lane is poison, and with poison the optimizer dropped a later
// bounds check: each lane is checked, except where constants show it is fine.
// RUN: %clang -target aarch64-linux-gnu -fsafe-c -ffreestanding -S -emit-llvm -O0 -Xclang -disable-llvm-passes %s -o - | FileCheck %s
typedef int v4 __attribute__((vector_size(16)));
typedef float f4 __attribute__((vector_size(16)));

// CHECK-LABEL: @shift(
// CHECK: icmp ule <4 x i32> %{{.*}}, splat (i32 31)
// CHECK: call i1 @llvm.vector.reduce.and.v4i1
// CHECK: shl <4 x i32>
v4 shift(v4 a, v4 b) { return a << b; }

// CHECK-LABEL: @divide(
// CHECK: icmp ne <4 x i32> %{{.*}}, zeroinitializer
// CHECK: icmp ne <4 x i32> %{{.*}}, splat (i32 -2147483648)
// CHECK: call i1 @llvm.vector.reduce.and.v4i1
// CHECK: sdiv <4 x i32>
v4 divide(v4 a, v4 b) { return a / b; }

// CHECK-LABEL: @constant(
// CHECK-NOT: reduce.and
// CHECK: ret <4 x i32>
v4 constant(v4 a) { return a >> 3; }

// CHECK-LABEL: @floats(
// CHECK-NOT: reduce.and
// CHECK: ret <4 x float>
f4 floats(f4 a, f4 b) { return a / b; }

// CHECK-LABEL: @lanes(
// CHECK: shufflevector {{.*}} <i32 0, i32 1, i32 2, i32 3>
// CHECK: call <4 x i32> @llvm.ctlz.v4i32(<4 x i32> %{{.*}}, i1 false)
v4 lanes(v4 a) { return __builtin_elementwise_clzg(__builtin_shufflevector(a, a, -1, 1, 2, 3)); }

// CHECK-LABEL: @complex_divide(
// CHECK: icmp ne i32 %{{.*}}, 0
// CHECK: br i1
// CHECK: sdiv i32
int complex_divide(_Complex int *a, _Complex int *b) { return __real__(*a / *b); }
