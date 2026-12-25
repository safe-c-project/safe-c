// project: TensorFlow (XLA)
// ref: https://github.com/tensorflow/tensorflow/commit/d0ab56ceb450b4832cf73a99fd90443979b28029
// fix: walk a copy of the list
#include <cstdio>
#include <string>
#include <vector>

struct Instruction {
  std::string name;
  std::vector<int> users;
};
struct Graph {
  std::vector<Instruction> instructions;
  void remove_user(int from, int user) {
    std::vector<int> kept;
    for (int u : instructions.at(static_cast<std::size_t>(from)).users)
      if (u != user) kept.push_back(u);
    instructions.at(static_cast<std::size_t>(from)).users = std::move(kept);
  }
};

int hoist_bitcast(Graph &g, int operand) {
  int removed = 0;
  const std::vector<int> users = g.instructions.at(static_cast<std::size_t>(operand)).users;
  for (int user : users) {
    g.remove_user(operand, user);
    ++removed;
  }
  return removed;
}

int main() {
  Graph g;
  Instruction p{std::string("parameter"), {}};
  p.users.push_back(1);
  p.users.push_back(2);
  p.users.push_back(3);
  g.instructions.push_back(p);
  std::printf("%d\n", hoist_bitcast(g, 0));
}
