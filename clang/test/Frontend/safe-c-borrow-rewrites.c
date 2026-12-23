// Two refusals whose fix is a small rewrite: the error says which, and the
// rewrite compiles.
// RUN: not %clang -fsafe-c -fsyntax-only -fno-diagnostics-color %s 2>&1 | FileCheck %s
// RUN: %clang -fsafe-c -fsyntax-only -DREWRITTEN %s

struct box { int *_Owned p; };
void use(int *p);
struct name { const char *_Static text; };

#ifndef REWRITTEN
void pick(struct box *a, struct box *b, int c) {
  // CHECK: [[@LINE+1]]:{{.*}}it points to different things on different paths; use it inside each branch, before they join [SC0001]
  int *p = c ? a->p : b->p;
  use(p);
}

struct name *getname(const char *s);
void putname(struct name *n);
void name(const char *s) {
  struct name *n = getname(s);
  // CHECK: [[@LINE+1]]:{{.*}}'const' or was made from one that is, {{.*}} declare that result '_Owned' [SC0005]
  putname(n);
}
#else
void pick(struct box *a, struct box *b, int c) {
  if (c)
    use(a->p);
  else
    use(b->p);
}

struct name *_Owned getname(const char *s);
void putname(struct name *_Owned n);
void name(const char *s) {
  struct name *_Owned n = getname(s);
  putname(n);
}
#endif
