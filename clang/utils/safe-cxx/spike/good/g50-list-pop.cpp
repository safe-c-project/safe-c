#include <algorithm>
#include <memory>
#include <vector>
struct Node {
  int v = 0;
  std::unique_ptr<Node> _Nullable next;
};
void pop(std::unique_ptr<Node> _Nullable &h) {
  if (h)
    h = std::move(h->next);
}
