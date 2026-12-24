// A definition of a library function replaces the library's in every file, and
// files that include the header rely on what the library's does: a 'read' that
// returned more than it was asked for led to a read past the end. The file with
// the definition need not include the header.
// RUN: %clang -fsafe-c -fsafe-c-bounds=proven -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s
#include <ptrcheck.h>
#include <stddef.h>

long read(int fd, void *__sized_by(n) p, size_t n);
long read(int fd, void *__sized_by(n) p, size_t n) { // expected-error {{'read' is the C library's}}
  (void)fd; (void)p; (void)n;
  return 4000;
}
size_t strnlen(const char *__counted_by(n) s, size_t n);
size_t strnlen(const char *__counted_by(n) s, size_t n) { // expected-error {{'strnlen' is the C library's}}
  return n ? (size_t)(s != 0) : 0;
}
int isdigit(int c);
int isdigit(int c) { return c; } // expected-error {{'isdigit' is the C library's}}

// Another file cannot call this one.
static int write(int c) { return c; }
int use(void) { return write(1); }

// Others rely only on 'abort' never returning, and its body is checked for that.
void abort(void) { while (1) { } }
void exit(int c) { (void)c; } // expected-error {{function declared 'noreturn' should not return}}
void __assert_fail(const char *__null_terminated a) { (void)a; } // expected-error {{'__assert_fail' is the C library's}}

// Replacing one on purpose, as a kernel does, needs '__unsafe' and gets no
// warning that it doesn't.
__unsafe int isupper(int c) { return c >= 'A' && c <= 'Z'; }
