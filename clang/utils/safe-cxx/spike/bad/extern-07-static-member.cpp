// expect: a mutable global or static variable
// A static data member declared in the class and defined in another file.
struct Counter { static int n; };
int main() { Counter::n = Counter::n + 1; return Counter::n; }
