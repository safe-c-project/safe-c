// project: PyTorch
// ref: https://github.com/pytorch/pytorch/commit/ae7df51232d19efe0197e179e19160e49b086ff7
// fix: declare the cache so it outlives the events
#include <cstdio>
#include <functional>
#include <memory>
#include <vector>

struct Event {
  int id = 0;
};

int main() {
  std::vector<int> free_ids(8, 0);
  {
    std::shared_ptr<const Event> kept = std::make_shared<const Event>(Event{7});
    free_ids[0] = kept->id;
  }
  std::printf("%d\n", free_ids[0]);
}
