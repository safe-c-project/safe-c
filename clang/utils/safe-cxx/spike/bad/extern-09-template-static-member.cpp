// expect: a mutable global or static variable
// A class template's static member, defined in another file.
template <class T> struct Counter { static T n; };
int main() { Counter<int>::n = 1; return Counter<int>::n; }
