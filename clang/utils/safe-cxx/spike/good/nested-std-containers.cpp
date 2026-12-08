// Ordinary nested owning containers (#174): each one repeats its element
// type in its std::allocator (and a map its key in std::less), which once
// counted towards the nesting limit.
// run:
#include <deque>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

struct WordIndex {
  std::map<std::string, std::vector<std::vector<std::string>>> word_classes;
};

std::size_t count_groups(const WordIndex &idx, const std::string &key) {
  return idx.word_classes.contains(key) ? idx.word_classes.at(key).size() : 0;
}

// Six levels.
using Deep = std::unordered_map<
    std::string,
    std::map<int, std::vector<std::deque<std::optional<
                      std::pair<std::string, std::vector<std::string>>>>>>>;

// A type that holds itself through a container.
struct Node {
  std::string name;
  std::vector<Node> kids;
};

int main() {
  WordIndex idx;
  idx.word_classes["a"].push_back({"x", "y"});
  Deep d;
  d["k"][1].emplace_back().push_back(
      std::make_pair(std::string("v"), std::vector<std::string>{"w"}));
  Node root{"root", {Node{"leaf", {}}}};
  return count_groups(idx, "a") == 1 && d["k"][1][0][0]->second[0] == "w" &&
                 root.kids.size() == 1
             ? 0
             : 1;
}
