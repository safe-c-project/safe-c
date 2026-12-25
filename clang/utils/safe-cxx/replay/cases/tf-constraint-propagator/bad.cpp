// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/commit/c9071ec29e013864cc166b788e0502fb586ab6f3
// cause: a reference to one map entry is read after inserting another entry rehashes the flat map
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

struct ConstraintState {
  std::vector<int> tiles;
};
class States {
public:
  ConstraintState &operator[](const std::string &name) {
    for (auto &e : table_)
      if (e.first == name) return e.second;
    table_.push_back({name, ConstraintState{}});
    return table_.back().second;
  }

private:
  std::vector<std::pair<std::string, ConstraintState>> table_;
};

int main() {
  States states;
  std::string producer("producer"), consumer("consumer");
  states[producer].tiles.push_back(16);
  states[producer].tiles.push_back(32);
  // The right side is evaluated first; the left side then inserts and moves it.
  states[consumer] = states[producer];
  std::printf("%zu\n", states[consumer].tiles.size());
}
