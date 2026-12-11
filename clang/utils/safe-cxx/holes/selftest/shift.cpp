// A UBSan error the judge must see (with plain clang++ as the checker): a shift past the width.
int f(int s) { return 1 << s; }
int main(int argc, char **) { return f(argc + 40) == 7; }
