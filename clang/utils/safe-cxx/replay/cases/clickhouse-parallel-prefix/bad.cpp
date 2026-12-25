// project: ClickHouse
// ref: https://github.com/ClickHouse/ClickHouse/commit/7b964b2292dbe28bbe7e0d08b7dc73f3d48cc84d
// cause: queued tasks refer to a function's locals, and an early exit leaves the function before they ran
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

struct Pool {
  std::vector<std::function<std::size_t()>> queue;
  std::size_t drain() {
    std::size_t n = 0;
    for (const auto &task : queue) n += task();
    queue.clear();
    return n;
  }
};

bool deserialize_prefix(Pool &pool, int columns, bool corrupt) {
  std::vector<std::string> states;
  for (int i = 0; i < columns; ++i) states.push_back(std::string("deserialization state of one column ") + std::to_string(i));
  for (std::size_t i = 0; i < states.size(); ++i)
    pool.queue.push_back([&states, i] { return states[i].size(); });
  if (corrupt) return false;
  std::printf("%zu\n", pool.drain());
  return true;
}

int main() {
  Pool pool;
  bool ok = deserialize_prefix(pool, 3, true);
  std::printf("%d %zu\n", ok ? 1 : 0, pool.drain());
}
