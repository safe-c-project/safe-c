// project: WebKit
// ref: https://github.com/WebKit/WebKit/commit/bbd73ca6e43642eb61c6ec6e6f1b56d7cfb189b4
// fix: queue the events and fire them after the loop
#include <cstdio>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

struct World;
struct Document {
  std::string url;
  std::function<void(World &)> on_progress;
};
struct World {
  std::unordered_map<int, Document> documents;
  int events = 0;
};

void update_registration(World &w) {
  std::vector<std::function<void(World &)>> tasks;
  for (const auto &[id, document] : w.documents) {
    tasks.push_back(document.on_progress);
    std::printf("%d %s\n", id, document.url.c_str());
  }
  for (const auto &task : tasks) task(w);
}

int main() {
  World w;
  w.documents[1] = Document{std::string("https://example.org/a/long/document/url"), [](World &world) {
                              world.documents.clear();
                              ++world.events;
                            }};
  update_registration(w);
  std::printf("%d\n", w.events);
}
