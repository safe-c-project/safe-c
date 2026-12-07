// Falling off a non-void function: was a run-time trap, now a compile error.
int f(int a) { if (a > 5) return 1; } int main(int argc, char**) { return f(argc); }
