// Library functions that change one list or file the whole program shares.
// expected-note@* 0+ {{stopped the ownership check}}
// RUN: %clang -fsafe-c -fsyntax-only -Xclang -verify %s
#include <pwd.h>
#include <grp.h>
#include <netdb.h>
#include <unistd.h>
void f(void) {
  setpwent();     // expected-error {{'setpwent'}} expected-note 0+ {{}}
  endpwent();     // expected-error {{'endpwent'}} expected-note 0+ {{}}
  endgrent();     // expected-error {{'endgrent'}} expected-note 0+ {{}}
  sethostent(1);  // expected-error {{'sethostent'}} expected-note 0+ {{}}
  endservent();   // expected-error {{'endservent'}} expected-note 0+ {{}}
}
__unsafe void one_thread(void) { setpwent(); endpwent(); }
int fine(void) { (void)close(3); return getpid() + (int)sleep(0); }
