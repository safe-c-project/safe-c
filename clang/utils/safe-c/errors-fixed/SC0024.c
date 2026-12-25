// why: Two threads that run `count++` at the same time can lose an update, and in C that is undefined behavior. Make it atomic, guard it with a lock, or give each thread its own.
_Atomic int count;
void f(void) {
  count++;
}
