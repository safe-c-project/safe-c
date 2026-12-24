// RUN: %clang_cc1 -fsyntax-only -fbounds-safety -verify %s
// RUN: %clang_cc1 -fsyntax-only -fexperimental-bounds-safety-attributes -verify %s

// A pointer's count or end pointer has to be reachable from the struct the
// pointer is in. The struct around it was accepted, and a read through the
// inner struct alone took whatever is at the count's offset as the count.

#include <ptrcheck.h>

struct Named { int n; struct A { int *__counted_by(n) p; } a; }; // expected-error {{'counted_by' field 'n' isn't within the same struct as the annotated pointer}} expected-note {{field 'n' declared here}}
struct Unnamed { int n; struct { int *__sized_by_or_null(n) p; } a; }; // expected-error {{'sized_by_or_null' field 'n' isn't within the same struct as the annotated pointer}} expected-note {{field 'n' declared here}}
struct Array { int n; struct { int *__counted_by(n) p; } a[4]; }; // expected-error {{'counted_by' field 'n' isn't within the same struct as the annotated pointer}} expected-note {{field 'n' declared here}}
struct End { int *e; struct B { int *__ended_by(e) p; } b; }; // expected-error {{'ended_by' field 'e' isn't within the same struct as the annotated pointer}} expected-note {{field 'e' declared here}}
struct UnnamedEnd { int *e; struct { int *__ended_by(e) p; } b; }; // expected-error {{'ended_by' field 'e' isn't within the same struct as the annotated pointer}} expected-note {{field 'e' declared here}}
struct Flex { int n; struct C { int q; int f[__counted_by(n)]; } c; }; // expected-error {{'counted_by' field 'n' isn't within the same struct as the annotated flexible array}} expected-note {{field 'n' declared here}}
struct Deep { int n; struct { struct { int *__counted_by(n) p; }; } d; }; // expected-error {{'counted_by' field 'n' isn't within the same struct as the annotated pointer}} expected-note {{field 'n' declared here}}

// Using a refused struct crashed the compiler.
int use(struct Named *v, int i) {
  int s[4] = {0};
  struct Named x = {.n = 4, .a = {0}};
  x.n = 4;
  x.a.p = s;
  (void)x;
  return v->a.p == 0;
}

struct Header { int len; };
struct Anonymous { int n; struct { int *__counted_by(n) p; }; };
struct AnonymousInUnion { int n; union { struct { int *__counted_by(n) p; }; int z; }; };
struct Contained { struct Header h; int f[__counted_by(h.len)]; };
struct ContainedInUnnamed { struct { struct Header h; int f[__counted_by(h.len)]; } c; };
struct SameName { int n; struct D { int n; int *__counted_by(n) p; } d; };
struct UnnamedOwn { struct { int n; int *__counted_by(n) p; int *e; int *__ended_by(e) q; } c; };
struct Constant { struct { int *__counted_by(4) p; } c; };
