// expect: implicit conversion of out of range value from 'double' to 'int' is undefined
// A floating constant too large for int: the result is undefined.
int main() {
  int big = 1e20;
  return big;
}
