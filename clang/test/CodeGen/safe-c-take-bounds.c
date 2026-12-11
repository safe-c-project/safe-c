// _Take of a counted pointer gives a wide pointer whose bounds come from the
// count. It used to give a plain (__single) pointer, and zero the count: any
// access past element 0 trapped at run time.
// RUN: %clang_cc1 -triple arm64-apple-macosx -emit-llvm -o - -fsafe-c -fbounds-safety \
// RUN:   -include safec.h %s | FileCheck %s
typedef __SIZE_TYPE__ size_t;
struct counted { int *_Nullable _Owned __counted_by(n) data; size_t n; };
struct sized { char *_Nullable _Owned __sized_by_or_null(n) data; int n; };
int *_Nullable __bidi_indexable take(struct counted *c) { return _Take(c->data); }
// CHECK-LABEL: define {{.*}} @take(
// CHECK: [[DATA:%.*]] = getelementptr inbounds nuw %struct.counted, ptr [[C:%.*]], i32 0, i32 0
// CHECK: [[V:%.*]] = load ptr, ptr [[DATA]]
// CHECK: store ptr null, ptr [[DATA]]
// CHECK: [[NP:%.*]] = getelementptr inbounds nuw %struct.counted, ptr {{.*}}, i32 0, i32 1
// CHECK: [[N:%.*]] = load i64, ptr [[NP]]
// CHECK: [[UP:%.*]] = getelementptr i32, ptr [[V]], i64 [[N]]
// CHECK: [[ISNULL:%.*]] = icmp eq ptr [[V]], null
// CHECK: [[UPPER:%.*]] = select i1 [[ISNULL]], ptr [[V]], ptr [[UP]]
// CHECK: store ptr [[V]]
// CHECK: store ptr [[UPPER]]
// CHECK: store ptr [[V]]
// CHECK-NOT: store i64 0

// A byte count: the bounds are n bytes; an int count is sign extended.
char *_Nullable __bidi_indexable take_sized(struct sized *s) { return _Take(s->data); }
// CHECK-LABEL: define {{.*}} @take_sized(
// CHECK: [[N32:%.*]] = load i32, ptr
// CHECK: [[N64:%.*]] = sext i32 [[N32]] to i64
// CHECK: getelementptr i8, ptr {{.*}}, i64 [[N64]]
// The '_or_null' count is kept: null is valid with any count, and a field
// sharing it still holds its buffer.
// CHECK-NOT: store i32 0
// CHECK: ret void
