struct Row {
  int a = 0;
  int b = 0;
};
extern const Row rows[8];
int main(int argc, char **argv) { return rows[argc].b; }
