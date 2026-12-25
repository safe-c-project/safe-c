// project: TensorFlow (XLA)
// ref: https://github.com/tensorflow/tensorflow/commit/49dabda0a8607241d84048514f8c0fffbd36fe5c
// fix: record the changes, apply them after the loop
#include <cstdio>
#include <map>
#include <string>
#include <vector>

class Allocation {
public:
  void add_use(std::string use) { uses_.push_back(std::move(use)); }
  void remove_use(const std::string &use) {
    std::string wanted = use;
    std::erase_if(uses_, [&wanted](const std::string &u) { return u == wanted; });
  }
  const std::vector<std::string> &uses() const { return uses_; }

private:
  std::vector<std::string> uses_;
};

void update(Allocation &a, const std::map<std::string, std::string> &renames) {
  std::vector<std::string> to_update;
  for (const std::string &use : a.uses())
    if (renames.contains(use)) to_update.push_back(use);
  for (const std::string &use : to_update) {
    a.remove_use(use);
    a.add_use(renames.at(use));
    a.add_use(renames.at(use) + ".copy");
  }
}

int main() {
  Allocation a;
  a.add_use(std::string("while.body.dot.7 operand 0 of the loop"));
  a.add_use(std::string("while.body.add.9 operand 1 of the loop"));
  std::map<std::string, std::string> renames;
  renames.insert_or_assign(std::string("while.body.dot.7 operand 0 of the loop"), std::string("fused.dot.7 operand 0"));
  renames.insert_or_assign(std::string("while.body.add.9 operand 1 of the loop"), std::string("fused.add.9 operand 1"));
  update(a, renames);
  std::printf("%zu\n", a.uses().size());
}
