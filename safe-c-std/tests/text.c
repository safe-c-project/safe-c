// Build from the repo root: build.noindex/bin/clang -fsafe-c -isysroot $(xcrun --show-sdk-path) safe-c-std/tests/text.c -o /tmp/text
/* Splitting, numbers and growing text, with no strtok, strchr or strcpy. */
#include "../text.h"
/* (exit, not return: a failed check ends the test, with whatever it holds) */
#define CHECK(x) do { if (!(x)) { printf("line %d: %s\n", __LINE__, #x); exit(1); } } while (0)

static long sum(struct str csv) {
  long total = 0;
  for (struct str rest = csv; rest.len; rest = str_after(rest, ',')) {
    long n;
    if (str_int(str_trim(str_before(rest, ',')), &n) == STR_OK)
      total += n;
  }
  return total;
}

static int is(struct str s, enum str_number_error e) {
  long v = 7;
  return str_int(s, &v) == e && v == 7;
}

static int not_float(struct str s, enum str_number_error e) {
  double d = 7;
  return str_float(s, &d) == e && d == 7;
}
static int is_float(struct str s, double want) {
  double d = 7;
  return str_float(s, &d) == STR_OK && d == want;
}
static int prefix(struct str s, double want, struct str rest) {
  double d = 7;
  size_t used = 0;
  return str_float_prefix(s, &used, &d) == STR_OK && d == want &&
         str_eq(str_part(s, used, s.len), rest);
}
static void floats(void) {
  CHECK(is_float(STR("0"), 0) && is_float(STR("-1.5e3"), -1500) && is_float(STR("2E-1"), 0.2));
  CHECK(is_float(STR(".5"), 0.5) && is_float(STR("5."), 5) && is_float(STR("007"), 7));
  CHECK(is_float(STR("0.1000000000000000055511151231257827021181583404541015625"), 0.1));
  CHECK(is_float(STR("1.7976931348623157e308"), DBL_MAX) && is_float(STR("1e-999"), 0));
  CHECK(not_float(STR("1e309"), STR_TOO_BIG) && not_float(STR("-1e309"), STR_TOO_BIG));
  CHECK(not_float(STR(""), STR_EMPTY) && not_float(STR("-"), STR_NOT_A_NUMBER));
  CHECK(not_float(STR("."), STR_NOT_A_NUMBER) && not_float(STR("e5"), STR_NOT_A_NUMBER));
  CHECK(not_float(STR("1e"), STR_NOT_A_NUMBER) && not_float(STR("1 "), STR_NOT_A_NUMBER));
  CHECK(not_float(STR(" 1"), STR_NOT_A_NUMBER) && not_float(STR("+1"), STR_NOT_A_NUMBER));
  CHECK(not_float(STR("nan"), STR_NOT_A_NUMBER) && not_float(STR("-inf"), STR_NOT_A_NUMBER));
  CHECK(not_float(STR("0x10"), STR_NOT_A_NUMBER) && not_float(STR("1\0002"), STR_NOT_A_NUMBER));
  CHECK(prefix(STR("1.5,2"), 1.5, STR(",2")) && prefix(STR("1e+"), 1, STR("e+")));
  CHECK(prefix(STR("1.2.3"), 1.2, STR(".3")) && prefix(STR("0x10"), 0, STR("x10")));
}

int main(void) {
  floats();
  CHECK(sum(STR("1, 20 ,x,-3,")) == 18);
  CHECK(sum(STR("")) == 0 && sum(STR(",,")) == 0);
  long v = 7;
  long a = 0, b = 0;
  CHECK(str_int(STR("9223372036854775807"), &a) == STR_OK && a == LONG_MAX);
  CHECK(str_int(STR("-9223372036854775808"), &b) == STR_OK && b == LONG_MIN);
  CHECK(is(STR("9223372036854775808"), STR_TOO_BIG) && is(STR("-9223372036854775809"), STR_TOO_BIG));
  CHECK(is(STR("-"), STR_NOT_A_NUMBER) && is(STR(""), STR_EMPTY) && is(STR("1x"), STR_NOT_A_NUMBER));
  CHECK(str_eq(str_after(STR("a=b=c"), '='), STR("b=c")) && str_after(STR("a"), '=').len == 0);
  CHECK(str_eq(str_trim(STR(" \t ")), STR("")) && !str_eq(STR("a"), STR("b")));
  CHECK(str_write(STR(""), "", stdout));
  struct text t = {0};
  CHECK(str_eq(text_str(&t), STR("")));
  for (int i = 0; i < 1000; i++)
    CHECK(text_add(&t, "abc", 3));
  CHECK(t.len == 3000 && str_eq(str_part(text_str(&t), 2997, 99), STR("abc")));
  FILE *_Owned _Nullable f = tmpfile();
  CHECK(f != NULL);
  if (!f)
    exit(1);
  fputs("abcd\n\nxy", f);
  rewind(f);
  int lines = 0;
  for (; text_line(&t, f); lines++)
    v = (long)t.len;
  fclose(f);
  CHECK(lines == 3 && v == 2);
  text_free(&t);
  CHECK(text_str(&t).len == 0);
  struct strings names = {0};
  CHECK(strings_count(&names) == 0 && strings_at(&names, 0).len == 0);
  for (int i = 0; i < 1000; i++)
    CHECK(strings_add(&names, i % 2 ? STR("Ada") : STR("")));
  CHECK(strings_count(&names) == 1000 && str_eq(strings_at(&names, 999), STR("Ada")));
  CHECK(str_eq(strings_at(&names, 998), STR("")) && strings_at(&names, 1000).len == 0);
  strings_free(&names);
  CHECK(strings_count(&names) == 0 && strings_at(&names, 0).len == 0 && strings_add(&names, STR("x")));
  strings_free(&names);
  puts("ok");
  return 0;
}
