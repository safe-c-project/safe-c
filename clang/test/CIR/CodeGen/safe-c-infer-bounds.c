// The facts safec-migrate reads (SafeCInferBounds.cpp), from plain C.
// RUN: %clang_cc1 -triple arm64-apple-macosx13 -fsyntax-only -mllvm -safe-c-infer-bounds %s | FileCheck %s
// Anywhere in the output, not only after the last match:
// RUN: %clang_cc1 -triple arm64-apple-macosx13 -fsyntax-only -mllvm -safe-c-infer-bounds %s \
// RUN:   | FileCheck %s --check-prefix=NONE --implicit-check-not="safec-param: cp 1" \
// RUN:     --implicit-check-not="safec-param: arr 0" --implicit-check-not="safec-param: late 0" \
// RUN:     --implicit-check-not="safec-param: past 0" --implicit-check-not="safec-needp: moved"
// NONE: safec-

typedef unsigned char u8;
typedef unsigned int u32;
typedef unsigned long size_t;
void *memcpy(void *, const void *, unsigned long);

// Indexed by constants 0..3: needs 4, an index actually used.
// CHECK-DAG: safec-param: {{.*}}safe-c-infer-bounds.c#rd4 0 {{.*}}safe-c-infer-bounds.c:[[@LINE+2]]:{{[0-9]+}} p p
// CHECK-DAG: safec-need: {{.*}}safe-c-infer-bounds.c#rd4 0 4 exact
static u32 rd4(const u8 *p) { return p[0] | p[3]; }

// Passed on unchanged: a call line, which migrate.ts solves.
// CHECK-DAG: safec-call: hdr {{.*}}#rd4 {{.*}}safe-c-infer-bounds.c:[[@LINE+1]] P0
u32 hdr(const u8 *h) { return rd4(h); }

// Arguments: a 2-element array, an offset into a local array, a local
// copied from a parameter (one element's bounds), an integer constant.
// CHECK-DAG: safec-call: small {{.*}}#rd4 {{.*}} a2
u32 small(void) { u8 b[2] = {0}; return rd4(b); }
// CHECK-DAG: safec-call: offset {{.*}}#rd4 {{.*}} l
u32 offset(void) { u8 b[8] = {0}; return rd4(b + 2); }
// CHECK-DAG: safec-call: copied {{.*}}#rd4 {{.*}} o
u32 copied(const u8 *q) { const u8 *c = q; c = q; return rd4(c) + q[0]; }

// Below a parameter, by a loop: counted by n (parameter 1).
// CHECK-DAG: safec-needp: sum 0 1
u32 sum(const u8 *p, size_t n) { u32 s = 0; for (size_t i = 0; i < n; i++) s += p[i]; return s; }
// CHECK-DAG: safec-call: twice sum {{.*}} P0 p1
u32 twice(const u8 *q, size_t m) { return sum(q, m) + sum(q, m); }

// 'i + 1 < n' bounds p[i + 1]; an early return bounds what follows; && too.
// CHECK-DAG: safec-needp: pairs 0 1
u32 pairs(const u8 *p, int n) { u32 s = 0; int i = 0; while (i + 1 < n) { s += p[i + 1]; i++; } return s; }
// CHECK-DAG: safec-needp: early 0 1
int early(const int *p, int n, int i) { if (i >= n) return -1; return p[i]; }
// CHECK-DAG: safec-needp: both 0 1
int both(const int *p, int n, int i) { return i < n && p[i] > 0; }

// A constant loop: 16, a guard's limit rather than an index seen.
// CHECK-DAG: safec-need: sixteen 0 16 bound
int sixteen(const int *p) { int s = 0; for (int i = 0; i < 16; i++) s += p[i]; return s; }

// Not bounded: the index moves before the access, the guard is one short,
// the bound is reassigned in the loop.
int late(const int *p, int n) { int s = 0, i = 0; while (i < n) { i++; s += p[i]; } return s; }
int past(const int *p, int n) { int s = 0; for (int i = 0; i < n; i++) s += p[i + 1]; return s; }
int moved(const int *p, int n) { int s = 0; for (int i = 0; i < n; i++) { s += p[i]; n = 0; } return s; }

// Fields: a loop over b->len bounds b->p by the field len.
struct buf { u8 *p; size_t len; };
// CHECK-DAG: safec-field: buf p {{.*}}safe-c-infer-bounds.c:[[@LINE-1]]:{{[0-9]+}}
// CHECK-DAG: safec-fint: buf len
// CHECK-DAG: safec-fuse: buf p flen
u32 bsum(struct buf *b) { u32 s = 0; for (size_t i = 0; i < b->len; i++) s += b->p[i]; return s; }
// len changes before the access: bad.
// CHECK-DAG: safec-fuse: buf p bad
void shrink(struct buf *b) { for (size_t i = 0; i < b->len; i++) { b->len--; b->p[i] = 0; } }

// Used as a pointer: its type must not change.
// CHECK-DAG: safec-address-taken: cb
void cb(u8 *o) { o[0] = 1; o[3] = 2; }
void (*table[])(u8 *) = {cb};

// 'y + 1' handed to memcpy may be read past index 1: no facts for y.
void cp(u32 *a, const u32 *y, int len) { memcpy(a, y + 1, len * 4); }

// Written as an array: it has a size already.
u32 arr(const u32 x[16]) { return x[0] + x[1]; }

// The field's address handed out: whatever gets it may store any pointer.
struct tbl { int *v; size_t n; };
void freep(void *pp);
// CHECK-DAG: safec-fuse: tbl v bad
int tsum(struct tbl *t) { int s = 0; for (size_t i = 0; i < t->n; i++) s += t->v[i]; freep(&t->v); return s; }
