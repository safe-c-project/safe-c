// Compiles: owners, borrows and bounds checks
// the safe way.
#include <memory>
#include <span>
#include <vector>

struct node {
  int value = 0;
  // _Nullable: the last node has no next.
  std::unique_ptr<node> _Nullable next;
};

int sum(std::span<const int> xs) {
  int total = 0;
  for (int x : xs)
    total += x;
  return total;
}

int main() {
  std::vector<int> v = {1, 2, 3};
  v.push_back(4);
  auto head = std::make_unique<node>(node{1, nullptr});
  head->next = std::make_unique<node>(node{2, nullptr});
  // next may be empty, so it is checked before use.
  node& first = *head;
  int second = first.next ? first.next->value : 0;
  // at() is checked: out of range throws.
  return sum(v) + v.at(0) + second;
}
