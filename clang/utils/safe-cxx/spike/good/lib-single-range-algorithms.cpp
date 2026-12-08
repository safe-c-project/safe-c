// Single-range algorithms that read or permute one whole range (#178).
// run:
#include <algorithm>
#include <vector>

bool inspect_and_partition(std::vector<int> &v) {
  const bool has_dup = std::adjacent_find(v.begin(), v.end()) != v.end();
  const bool sorted_prefix = std::is_sorted_until(v.begin(), v.end()) == v.end();
  const auto is_pos = [](int x) { return x > 0; };
  (void)std::partition(v.begin(), v.end(), is_pos);
  const bool part_ok = std::is_partitioned(v.begin(), v.end(), is_pos);
  (void)std::partition_point(v.begin(), v.end(), is_pos);
  (void)std::stable_partition(v.begin(), v.end(), is_pos);
  return has_dup && !sorted_prefix && part_ok;
}

int main() {
  std::vector<int> v{-1, 3, 3, -2, 5};
  return inspect_and_partition(v) && v[0] > 0 && v[4] < 0 ? 0 : 1;
}
