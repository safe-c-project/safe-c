// RUN: %clang_cc1 -fsyntax-only -fsafe-c -fbounds-safety -fnullability-safety \
// RUN:   -fnullability-default=nonnull -include safec.h -verify %s
// RUN: %clang_cc1 -fsyntax-only -fsafe-c -fbounds-safety -fnullability-safety \
// RUN:   -fnullability-default=nonnull -include safec.h -verify=expected,nobody -DNO_BODY %s

// Callers may pass null to a parameter that the function tests, if its body
// has no error when it is null. Otherwise the call is refused.
#define NULL ((void *)0)
__attribute__((noreturn)) static void stop(int c) { for (;;) {} }
static void say(void) {}
struct J {
  int k;
  const struct J *_Static _Nullable next;
  const struct J *_Static _Nullable other;
};

int returns_early(const struct J *j) {
  if (!j)
    return 0;
  return j->k;
}
int returns_early_null(void) { return returns_early(NULL); }

int after_test(const struct J *j) {
  if (!j)
    say();
  return j->k; // expected-note {{the test doesn't cover this use}}
}
int after_test_null(void) { return after_test(NULL); } // expected-error {{passing nullable pointer to nonnull parameter 'j'}} expected-note {{add a null check}}
int after_test_ok(const struct J *j) { return after_test(j); }

int before_test(const struct J *j) {
  int k = j->k; // expected-note {{the test doesn't cover this use}}
  return j ? k : 0;
}
int before_test_null(void) { return before_test(NULL); } // expected-error {{passing nullable pointer to nonnull parameter 'j'}} expected-note {{add a null check}}

// The body passes null on, to a function that can't take it.
int relay(const struct J *j) {
  return j == NULL ? after_test(j) : 0; // expected-note {{the test doesn't cover this use}}
}
int relay_null(void) { return relay(NULL); } // expected-error {{passing nullable pointer to nonnull parameter 'j'}} expected-note {{add a null check}}

const struct J *same(const struct J *j) {
  if (!j)
    say();
  return j; // expected-note {{the test doesn't cover this use}}
}
int same_null(void) { return same(NULL)->k; } // expected-error {{passing nullable pointer to nonnull parameter 'j'}} expected-note {{add a null check}}

// An error the body has anyway is no reason to refuse the call.
int own_error(const struct J *j, const struct J *_Nullable q) {
  return j ? j->k : q->k; // expected-error {{dereference of nullable pointer}} expected-note {{add a null check}}
}
int own_error_null(const struct J *q) { return own_error(NULL, q); }

// Each may be null, but not both.
int either_one(const struct J *a, const struct J *b) {
  if (!a)
    return b ? b->k : 0;
  if (!b)
    say();
  return a->k + b->k; // expected-note {{the test doesn't cover this use}}
}
int either_a(const struct J *b) { return either_one(NULL, b); }
int either_b(const struct J *a) { return either_one(a, NULL); } // expected-error {{passing nullable pointer to nonnull parameter 'b'}} expected-note {{add a null check}}

// A function that calls itself, or two that call each other.
int count(const struct J *j) {
  if (!j)
    return 0;
  return 1 + count(j->next) + count(j->other);
}
int odd(const struct J *j);
int even(const struct J *j) { return j ? odd(j->next) : 1; }
int odd(const struct J *j) { return j ? even(j->next) : 0; }
int cycles_null(void) { return count(NULL) + even(NULL) + odd(NULL); }

int second(const struct J *j, int n);
int first(const struct J *j, int n) {
  if (!j)
    say();
  return second(j, n); // expected-note {{the test doesn't cover this use}}
}
int second(const struct J *j, int n) {
  if (!j)
    say();
  return n ? first(j, n - 1) : j->k; // expected-note {{the test doesn't cover this use}}
}
int first_null(void) { return first(NULL, 1); } // expected-error {{passing nullable pointer to nonnull parameter 'j'}} expected-note {{add a null check}}
int second_null(void) { return second(NULL, 1); } // expected-error {{passing nullable pointer to nonnull parameter 'j'}} expected-note {{add a null check}}

// A pointer to the function, or a prototype, says nothing about its body.
int (*pointer)(const struct J *) = returns_early;
int pointer_null(void) { return pointer(NULL); } // expected-error {{passing nullable pointer to nonnull parameter 1}} expected-note {{add a null check}}
int elsewhere(const struct J *j);
int elsewhere_null(void) { return elsewhere(NULL); } // expected-error {{passing nullable pointer to nonnull parameter 'j'}} expected-note {{add a null check}}

// This tests the next one, so callers may not pass null.
int walk(const struct J *j) {
  int n = 0;
  for (;;) {
    n += j->k;
    j = j->next;
    if (!j)
      return n;
  }
}
int walk_null(void) { return walk(NULL); } // expected-error {{passing nullable pointer to nonnull parameter 'j'}} expected-note {{add a null check}}

// A function whose body shows that it never returns is like a _Noreturn one.
#ifdef NO_BODY
void die(void);
#else
static void die(void) {
  say();
  stop(1);
}
#endif
static void spin(void) {
  for (;;) {
  }
}
static void either(int c) {
  if (c)
    stop(1);
  spin();
}
static void maybe(int c) {
  if (c)
    stop(1);
}
int dies(const struct J *j) {
  if (!j)
    die();
  return j->k; // nobody-note {{the test doesn't cover this use}}
}
int dies_null(void) { return dies(NULL); } // nobody-error {{passing nullable pointer to nonnull parameter 'j'}} nobody-note {{add a null check}}
int dies_either_way(const struct J *j) {
  if (!j)
    either(2);
  return j->k;
}
int dies_either_way_null(void) { return dies_either_way(NULL); }
int may_die(const struct J *j, int c) {
  if (!j)
    maybe(c);
  return j->k; // expected-note {{the test doesn't cover this use}}
}
int may_die_null(void) { return may_die(NULL, 1); } // expected-error {{passing nullable pointer to nonnull parameter 'j'}} expected-note {{add a null check}}
int dies_sometimes(const struct J *j, int c) {
  if (!j && c)
    spin();
  return j->k; // expected-note {{the test doesn't cover this use}}
}
int dies_sometimes_null(void) { return dies_sometimes(NULL, 1); } // expected-error {{passing nullable pointer to nonnull parameter 'j'}} expected-note {{add a null check}}
