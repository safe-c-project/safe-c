// safe::guarded<T> (safe-cxx-std) on one thread: a guard per block, a
// reference from get() used while its guard lives, and a guarded in a
// container and in std::optional.
// run:
#include <safe/guarded.hpp>
#include <map>
#include <optional>
#include <string>
#include <vector>

struct Counts {
  std::map<std::string, int> by_word;
  int total = 0;
};

void add(const safe::guarded<Counts> &g, const std::string &w) {
  auto l = g.lock();
  Counts &c = l.get();
  ++c.by_word[w];
  ++c.total;
}

int main() {
  safe::guarded<Counts> counts;
  add(counts, "a");
  add(counts, "b");
  add(counts, "a");
  {
    auto l = counts.lock();
    int &a = l.get().by_word["a"];
    if (a != 2 || (*l).total != 3)
      return 1;
    a = 10;
  }
  safe::guarded<std::vector<int>> v(std::vector<int>{1, 2, 3});
  {
    auto l = v.lock();
    l.get().push_back(4);
    int &last = l.get().back();
    last += 1;
  }
  int sum = 0;
  {
    auto l = v.lock();
    for (int x : l.get())
      sum += x;
  }
  std::optional<safe::guarded<int>> o;
  o.emplace(5);
  {
    auto l = o->lock();
    l.get() += 1;
  }
  int six = *o->lock();
  o.reset();
  return sum == 11 && six == 6 && counts.lock().get().by_word["a"] == 10 ? 0 : 2;
}
