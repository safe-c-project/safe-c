// project: ClickHouse
// ref: https://github.com/ClickHouse/ClickHouse/commit/53bd4d0c97533cf29dde01ba0a7a649e4ab3da39
// cause: a comparator returns true for two read-only disks in both orders, so sort walks past the end
#include <algorithm>
#include <cstdio>
#include <vector>

struct Disk {
  bool read_only = false;
  long unreserved = 0;
};

bool less_used(const Disk &a, const Disk &b) {
  if (a.read_only) return true;
  if (b.read_only) return false;
  return a.unreserved < b.unreserved;
}

int main() {
  std::vector<Disk> disks;
  for (int i = 0; i < 200; ++i) disks.push_back(Disk{true, 100 - i % 7});
  std::sort(disks.begin(), disks.end(), less_used);
  std::printf("%ld\n", disks.front().unreserved);
}
