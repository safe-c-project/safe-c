// A char buffer cast to a counted pointer leaves room that need not be a whole
// number of elements, so the count checks divide the room without 'exact': an
// exact sdiv of 20 bytes by 12 is poison, and -O1 then passed 2 elements in 20
// bytes and trapped on 2 elements in 472 (md4c md_verbatim_lines_at).
// RUN: %clang_cc1 -mllvm -safec-panic-messages=false -triple arm64-apple-macosx -fsafe-c -fbounds-safety -fnullability-safety \
// RUN:   -fnullability-default=nonnull -include safec.h -O0 -emit-llvm -o - %s | FileCheck %s
typedef struct { unsigned beg, end, indent; } VL;
__unsafe VL *__counted_by(n) lines_at(char *__bidi_indexable bytes, unsigned n) {
  return (VL *__bidi_indexable)(bytes + 8);
}
// CHECK-LABEL: define {{.*}}@lines_at(
// CHECK-NOT: sdiv exact
// CHECK: %sub.ptr.div = sdiv i64 %sub.ptr.sub, 12
// CHECK: ret

typedef struct { unsigned n; VL lines[__counted_by(n)]; } Block;
__unsafe Block *block_at(char *__bidi_indexable bytes) {
  return (Block *__bidi_indexable)bytes;
}
// CHECK-LABEL: define {{.*}}@block_at(
// CHECK-NOT: sdiv exact
// CHECK: %flex.avail.count.div = sdiv i64 %flex.avail.count, 12
// CHECK: ret

// Ordinary pointer subtraction under Safe C is not exact either: the operands
// may come from such a cast.
long diff(VL *__bidi_indexable p) { return __ptr_upper_bound(p) - p; }
// CHECK-LABEL: define {{.*}}@diff(
// CHECK-NOT: sdiv exact
// CHECK: sdiv i64 %{{.*}}, 12
