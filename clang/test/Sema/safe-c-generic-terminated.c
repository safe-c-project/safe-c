// glibc 2.44 wraps strchr, strrchr and memchr in _Generic(0 ? (PTR) : (void *) 1, ...)
// under _GNU_SOURCE and C23. A controlling expression is never evaluated, so mixing a
// terminated and an unterminated pointer there is not an error, and it must not crash
// (issue #254). The same ?: in evaluated code is still refused.
// RUN: %clang_cc1 -fsyntax-only -fsafe-c -fbounds-safety -fnullability-safety \
// RUN:   -fnullability-default=nonnull -include safec.h -verify %s

#define __glibc_const_generic(PTR, CTYPE, CALL) \
  _Generic (0 ? (PTR) : (void *) 1,             \
            const void *: (CTYPE) (CALL),       \
            default: CALL)

char *__null_terminated my_strrchr(const char *__null_terminated s, int c);
#define my_strrchr(S, C) __glibc_const_generic (S, const char *, my_strrchr (S, C))

int last_is_slash(const char *__null_terminated file) {
  const char *__null_terminated base = my_strrchr(file, '/');
  return base ? 1 : 0;
}

int generic_only(const char *__null_terminated file) {
  return _Generic(0 ? (file) : (void *) 1, const void *: 1, default: 2);
}

unsigned long in_sizeof(const char *__null_terminated file) {
  return sizeof(0 ? (file) : (void *) 1);
}

const void *evaluated(int c, const char *__null_terminated file, char *__bidi_indexable buf) {
  return c ? file : (void *) buf; // expected-error {{is an unsafe operation}}
}
