// Pointers to objects with no elements, or whose type says nothing of their
// size, must not stop a correct program; one byte too far still does.
// RUN: %clang -fsafe-c -O2 -S -emit-llvm -o - %s | FileCheck %s
#include <safec.h>
#include <stdlib.h>
struct foo { int x; };
struct e { int fd; short a, b; };
struct list { long next; int len; struct e es[] __counted_by(len); };

// The length and the elements start in the struct's last 8 bytes.
// CHECK-LABEL: define {{.*}}@read_len(
// CHECK: icmp eq ptr %p, null
// CHECK-NOT: icmp
// CHECK: ret i32
int read_len(struct list *p) {
  struct list *h = p;
  return h->len;
}
// CHECK-LABEL: define {{.*}}@read_element(
// CHECK: panic
int read_element(struct list *p, int i) { return p->es[i].fd; }

// CHECK-LABEL: define {{.*}}@through_void(
// CHECK-NOT: panic
// CHECK: ret ptr
void *through_void(struct foo *p) {
  void *tmp = p;
  return tmp;
}
// CHECK-LABEL: define {{.*}}@past_void(
// CHECK: panic
void past_void(struct foo *p, char *__counted_by(n) d, size_t n) {
  void *tmp = p;
  __builtin_memcpy(d, tmp, n);
}
// An empty block can be passed on as 'void *', but not as something to read.
// CHECK-LABEL: define {{.*}}@empty_int(
// CHECK: panic
int *_Owned _Nullable empty_int(size_t n) { return malloc(n); }
