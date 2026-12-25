// project: SerenityOS
// ref: https://github.com/SerenityOS/serenity/commit/a9cc61224d7a58d2f83473b8c09a88e63b9a9c5b
// cause: a deferred callback captures reference parameters that are gone when the event loop runs it
#include <cstdio>
#include <functional>
#include <string>
#include <utility>
#include <vector>

struct Deferred {
  std::function<void()> run;
};
class EventLoop {
public:
  void deferred_invoke(Deferred d) { queue_.push_back(std::move(d)); }
  void pump() {
    std::vector<Deferred> ready = std::exchange(queue_, std::vector<Deferred>());
    for (const Deferred &d : ready) d.run();
  }

private:
  std::vector<Deferred> queue_;
};

void on_file_error(EventLoop &loop, const std::string &path, int error) {
  loop.deferred_invoke(Deferred{[&] { std::printf("cannot open %s: %d\n", path.c_str(), error); }});
}

int main() {
  EventLoop loop;
  on_file_error(loop, std::string("/home/anon/Documents/a-long-file-name.txt"), 2);
  loop.pump();
}
