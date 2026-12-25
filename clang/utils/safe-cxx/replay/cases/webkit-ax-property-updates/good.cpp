// project: WebKit
// ref: https://github.com/WebKit/WebKit/commit/d0b051217fdc7d755f01e3ae08afb7b842cb2462
// fix: exchange the pending updates with an empty map first
#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

class AXTree {
public:
  void queue(int node, std::string property) { needs_update_[node].push_back(std::move(property)); }
  int process() {
    int sent = 0;
    auto updates = std::exchange(needs_update_, std::map<int, std::vector<std::string>>());
    for (const auto &[node, properties] : updates)
      for (const std::string &p : properties) sent += send(node, p);
    return sent;
  }

private:
  int send(int node, const std::string &property) {
    if (property == "is-ignored, which may unignore the node") queue(node, std::string("revealable-text"));
    return static_cast<int>(property.size());
  }
  std::map<int, std::vector<std::string>> needs_update_;
};

int main() {
  AXTree t;
  t.queue(1, std::string("is-ignored, which may unignore the node"));
  t.queue(1, std::string("title-ui-element-of-the-node, a long name"));
  std::printf("%d\n", t.process());
  std::printf("%d\n", t.process());
}
