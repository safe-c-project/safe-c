// expect: reaching a non-const object through a const std::unique_ptr
// A non-const method through *p on a const unique_ptr (#198).
#include <memory>
struct Node {
  int x = 0;
  void mutate() { x = 1; }
};
void mut_call(const std::unique_ptr<Node>& p) { (*p).mutate(); }
int main() { return 0; }
