// _Take(lv) loads the pointer and stores null. A _Nullable counted field is
// '_or_null', so its count is kept (null is valid with any count) and goes
// into the result's bounds. The struct pointer is evaluated once. Safe C's
// kind annotations emit nothing.
// RUN: %clang_cc1 -triple arm64-apple-macosx -emit-llvm -o - -fsafe-c -fbounds-safety \
// RUN:   -include safec.h %s | FileCheck %s
typedef __SIZE_TYPE__ size_t;
struct counted { int *_Nullable _Owned __counted_by(n) data; size_t n; };
struct counted *next(void);
int *_Nullable __bidi_indexable take(void) { return _Take(next()->data); }
// CHECK-LABEL: define {{.*}} @take(
// CHECK: [[C:%.*]] = call ptr @next()
// CHECK-NOT: @next
// CHECK-NOT: annotation
// CHECK: [[DATA:%.*]] = getelementptr inbounds nuw %struct.counted, ptr [[C]], i32 0, i32 0
// CHECK: [[V:%.*]] = load ptr, ptr [[DATA]]
// CHECK: store ptr null, ptr [[DATA]]
// CHECK: [[N:%.*]] = getelementptr inbounds nuw %struct.counted, ptr {{.*}}, i32 0, i32 1
// CHECK: load i64, ptr [[N]]
// CHECK-NOT: store i64 0
// CHECK: ret void

// A local pointer to the struct is a wide (bounds-carrying) pointer, and an
// array element has no pointer at all; both used to crash.
 struct counted *_Nullable pick(void);
int *_Nullable __bidi_indexable take_local(void) {
  struct counted *_Nullable p = pick();
  if (!p)
    return 0;
  return _Take(p->data);
}
// CHECK-LABEL: define {{.*}} @take_local(
// CHECK: store ptr null
// CHECK-NOT: store i64 0
int *_Nullable __bidi_indexable take_elem(struct counted * __counted_by(2) a) {
  return _Take(a[1].data);
}
// CHECK-LABEL: define {{.*}} @take_elem(
// CHECK: store ptr null
// CHECK-NOT: store i64 0
