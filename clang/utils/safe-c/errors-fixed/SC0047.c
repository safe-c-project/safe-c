// why: `f` was compiled before `stop` said that it never returns, so the two disagree on what happens after the call. Make the promise on the first declaration.
_Noreturn void stop(int code);
void f(void) {
  stop(1);
}
