// RUN: %clang -fsafe-c -fsafe-c-bounds=runtime -Xclang -verify -Xclang -verify-ignore-unexpected=note -fsyntax-only %s
// REQUIRES: system-darwin

// What a signal handler may do (C23 J.2 items 129, 130 and 132).
#include <signal.h>
#include <unistd.h>

static _Thread_local int plain;
static _Atomic int flag;
static void returns(int s) { flag = s; }
static void torn(int s) { plain = s; }
_Noreturn static void ends(int s) { (void)s; _exit(1); }

void faults(void) { signal(SIGSEGV, returns); } // expected-error {{may not return}}
void unknown(int n) { signal(n, returns); }     // expected-error {{may not return}}
void handled(void) { signal(SIGSEGV, ends); }
void interrupt(void) { signal(SIGINT, returns); }
void tearing(void) { signal(SIGINT, torn); } // expected-error {{in the middle of a change to 'plain'}}
