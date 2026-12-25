// project: WebKit
// ref: https://github.com/WebKit/WebKit/commit/55ffc93c06b7419bd505be5473ab6848b4a22061
// fix: copy the set to a vector first
#include <cstdio>
#include <set>
#include <string>
#include <vector>

class Timelines {
public:
  void add(std::string animation) { relevant_.insert(std::move(animation)); }
  void attach(std::string animation) {
    relevant_.erase(animation);
    attached_.push_back(std::move(animation));
  }
  void styleable_was_removed() {
    std::vector<std::string> snapshot;
    for (const std::string &animation : relevant_) snapshot.push_back(animation);
    for (const std::string &animation : snapshot) attach(animation);
  }
  std::size_t attached() const { return attached_.size(); }

private:
  std::set<std::string> relevant_;
  std::vector<std::string> attached_;
};

int main() {
  Timelines t;
  t.add(std::string("fade-in-the-navigation-bar-animation"));
  t.add(std::string("rotate-the-loading-spinner-animation"));
  t.styleable_was_removed();
  std::printf("%zu\n", t.attached());
}
