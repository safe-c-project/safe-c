// expect: indexing a C array or raw pointer
// Where it is read, the table's bound is not known yet, so there is nothing
// to check the index against.
extern const char kTable[];
int main(int argc, char**) { return kTable[argc + 7]; }
extern const char kTable[] = "abc";
