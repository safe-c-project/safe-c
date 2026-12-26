// Which programs safe-c-link-check accepts, for ELF and for Mach-O.
// REQUIRES: x86-registered-target, aarch64-registered-target
// RUN: rm -rf %t && split-file %s %t

// DEFINE: %{case} =
// DEFINE: %{cc} = %clang -fsafe-c -fsafe-c-link-records -mllvm -safe-c-ownership=false -ffreestanding -nostdinc -c ../*.c
// DEFINE: %{elf} = mkdir %t/%{case}/elf && cd %t/%{case}/elf && %{cc} -target x86_64-linux-gnu
// DEFINE: %{macho} = mkdir %t/%{case}/macho && cd %t/%{case}/macho && %{cc} -target arm64-apple-macos
// DEFINE: %{accept} = safe-c-link-check -o stamp.s *.o && FileCheck --check-prefix=STAMP --input-file=stamp.s %s
// DEFINE: %{refuse} = not safe-c-link-check -o stamp.s *.o 2>&1 | FileCheck --implicit-check-not=error: --check-prefix=%{case} %s && not ls stamp.s
// DEFINE: %{links} = %{elf} && %{accept} && %{macho} && %{accept}
// DEFINE: %{fails} = %{elf} && %{refuse} && %{macho} && %{refuse}
// STAMP: .globl {{_?}}__safec_link_checked.

// Both files see the same types.
// REDEFINE: %{case} = agree
// RUN: %{links}

// The defining file only declares B, which the using file sees in full.
// REDEFINE: %{case} = opaque_definer
// RUN: %{links}

// Two structs named priv that never meet.
// REDEFINE: %{case} = private_same_name
// RUN: %{links}

// One file can have two structs of one name, and only one is shared.
// REDEFINE: %{case} = scoped_same_name
// RUN: %{links}

// REDEFINE: %{case} = array_size
// RUN: %{fails}
// array_size: error: 't' is declared in {{.*}}/use.c with another type than {{.*}}/def.c defines{{$}}

// REDEFINE: %{case} = struct_differs
// RUN: %{fails}
// struct_differs: error: {{.*}}/def.c and {{.*}}/use.c define struct P differently and pass it between them{{$}}

// A struct whose only name is a typedef's.
// REDEFINE: %{case} = typedef_differs
// RUN: %{fails}
// typedef_differs: error: {{.*}}/def.c and {{.*}}/use.c define P differently and pass it between them{{$}}

// The file between the two that disagree sees A only declared.
// REDEFINE: %{case} = differs_through_opaque
// RUN: %{fails}
// differs_through_opaque: error: {{.*}}/other.c and {{.*}}/use.c define struct B differently and pass it between them{{$}}

// A holds B, whose field points to the C that differs.
// REDEFINE: %{case} = held_by_value
// RUN: %{fails}
// held_by_value: error: {{.*}}/def.c and {{.*}}/use.c define struct C differently and pass it between them{{$}}

// The middle file sees neither struct in full, and A reaches it in a variable.
// REDEFINE: %{case} = chain
// RUN: %{fails}
// chain: error: {{.*}}/first.c and {{.*}}/last.c define struct B differently and pass it between them{{$}}

// A definition with no records was not compiled as Safe C.
// REDEFINE: %{case} = not_safe_c
// RUN: %{elf} && %clang -target x86_64-linux-gnu -c ../plain/raw.c && %{refuse}
// RUN: %{macho} && %clang -target arm64-apple-macos -c ../plain/raw.c && %{refuse}
// not_safe_c: error: 'raw' is used by {{.*}}/use.c, and no Safe C file defines it{{$}}

//--- agree/def.c
struct B { int x; };
struct A { struct B *b; int n; };
int f(struct A *a) { return a->n + a->b->x; }

//--- agree/use.c
struct B { int x; };
struct A { struct B *b; int n; };
int f(struct A *a);
int g(struct A *a) { return f(a); }

//--- opaque_definer/def.c
struct B;
struct A { struct B *b; int n; };
int f(struct A *a) { return a->n; }

//--- opaque_definer/use.c
struct B { int x; };
struct A { struct B *b; int n; };
int f(struct A *a);
int g(struct A *a) { return f(a) + a->b->x; }

//--- private_same_name/x.c
struct priv { int a; };
int px(struct priv *p) { return p->a; }

//--- private_same_name/y.c
struct priv { long a; long b; };
long py(struct priv *p) { return p->b; }

//--- private_same_name/z1.c
struct priv { int a; };
int px(struct priv *p);
int z1(struct priv *p) { return px(p); }

//--- private_same_name/z2.c
struct priv { long a; long b; };
long py(struct priv *p);
long z2(struct priv *p) { return py(p); }

//--- scoped_same_name/def.c
struct P { int x; };
int f(struct P *p) { return p->x; }
struct Q { int y; };
int g(struct Q *q) { return q->y; }

//--- scoped_same_name/use.c
struct P { int x; };
int f(struct P *p);
int h(struct P *p) {
  struct Q { int y; } q = {0};
  extern int g(struct Q *q);
  { struct P { long other; } mine = {0}; (void)mine; }
  return f(p) + g(&q);
}

//--- array_size/def.c
int t[1];

//--- array_size/use.c
extern int t[1000];
int r(int i) { return t[i]; }

//--- struct_differs/def.c
struct P { int x; };
int f(struct P *p) { return p->x; }

//--- struct_differs/use.c
struct P { long x; long y; };
int f(struct P *p);
int g(struct P *p) { p->y = 1; return f(p); }

//--- typedef_differs/def.c
typedef struct { int x; } P;
int f(P *p) { return p->x; }

//--- typedef_differs/use.c
typedef struct { long x; long y; } P;
int f(P *p);
int g(P *p) { p->y = 1; return f(p); }

//--- differs_through_opaque/use.c
struct B { int x; };
struct A { struct B *b; int n; };
int f(struct A *a);
int g(struct A *a) { a->b->x = 1; return f(a); }

//--- differs_through_opaque/mid.c
struct A;
int h(struct A *a);
int f(struct A *a) { return h(a); }

//--- differs_through_opaque/other.c
struct B { long x; long y; };
struct A { struct B *b; int n; };
int h(struct A *a) { return (int)a->b->y; }

//--- held_by_value/def.c
struct C { int x; };
struct B { struct C *c; };
struct A { struct B b; int n; };
int f(struct A *a) { return a->b.c->x; }

//--- held_by_value/use.c
struct C { long x; long y; };
struct B { struct C *c; };
struct A { struct B b; int n; };
int f(struct A *a);
int g(struct A *a) { a->b.c->y = 1; return f(a); }

//--- chain/first.c
struct B { int x; };
struct A { struct B *b; };
struct B b = {1};
struct A a = {&b};

//--- chain/middle.c
struct B;
struct A;
extern struct A a;
int last(struct A *p);
int middle(void) { return last(&a); }

//--- chain/last.c
struct B { long x; long y; };
struct A { struct B *b; };
int last(struct A *p) { return (int)p->b->y; }

//--- not_safe_c/plain/raw.c
int raw(int x) { return x + 1; }

//--- not_safe_c/use.c
int raw(int x);
int u(int x) { return raw(x); }
