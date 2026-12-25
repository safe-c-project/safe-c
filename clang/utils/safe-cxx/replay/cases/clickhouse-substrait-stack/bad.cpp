// project: ClickHouse
// ref: https://github.com/ClickHouse/ClickHouse/commit/3e11510bf31d4195bbd4817a16ca7bff33058cd0
// cause: a reference to the top stack frame is written after push_back grows the stack
#include <cstddef>
#include <cstdio>
#include <vector>

struct Node {
  int value = 0;
  std::vector<Node> children;
};
struct Frame {
  std::vector<std::size_t> path;
  std::size_t next_child = 0;
};

const Node &at_path(const Node &root, const std::vector<std::size_t> &path) {
  if (path.empty()) return root;
  std::vector<std::size_t> rest;
  for (std::size_t i = 1; i < path.size(); ++i) rest.push_back(path[i]);
  return at_path(root.children[path[0]], rest);
}

int walk(const Node &root) {
  int total = 0;
  std::vector<Frame> stack;
  stack.push_back(Frame{});
  while (!stack.empty()) {
    Frame &frame = stack.back();
    const Node &node = at_path(root, frame.path);
    if (frame.next_child == node.children.size()) {
      total += node.value;
      stack.pop_back();
      continue;
    }
    std::vector<std::size_t> child = frame.path;
    child.push_back(frame.next_child);
    stack.push_back(Frame{child, 0});
    ++frame.next_child;
  }
  return total;
}

int main() {
  Node leaf{3, {}}, mid{2, {}}, root{1, {}};
  mid.children.push_back(leaf);
  root.children.push_back(mid);
  root.children.push_back(leaf);
  std::printf("%d\n", walk(root));
}
