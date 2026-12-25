// project: PyTorch
// ref: https://github.com/pytorch/pytorch/commit/ae7df51232d19efe0197e179e19160e49b086ff7
// cause: a deleter returns events to a cache that was destroyed first
#include <cstdio>
#include <functional>
#include <memory>
#include <vector>

struct Event {
  int id = 0;
};

int main() {
  std::shared_ptr<const Event> kept = std::make_shared<const Event>();
  {
    std::vector<int> free_ids(8, 0);
    kept = std::shared_ptr<const Event>(std::make_unique<Event>(Event{7}).release(), [&free_ids](const Event *e) {
      free_ids[0] = e->id;
      delete e;
    });
  }
  std::printf("%d\n", kept->id);
}
