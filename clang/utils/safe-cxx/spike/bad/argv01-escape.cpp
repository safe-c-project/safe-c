// expect: using main's argv other than as argv[i]
// argv used other than as argv[i]: the copy has no bound the checker knows.
void take(char **p);
int main(int argc, char **argv) {
  take(argv);
  return argc;
}
