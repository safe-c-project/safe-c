// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/commit/3cbb917b4714766030b28eba9fb41bb97ce9ee02
// fix: CVE-2020-15200: require the first split to be zero
#include <cstdio>
#include <map>
#include <stdexcept>
#include <vector>

using Counts = std::map<long, float>;

std::vector<Counts> ragged_count(const std::vector<long> &splits, const std::vector<long> &values) {
  if (splits.size() < 2) throw std::runtime_error("Must provide at least 2 elements for the splits");
  if (splits.front() != 0) throw std::runtime_error("Splits must start with 0");
  const long num_values = static_cast<long>(values.size());
  if (splits.back() < num_values) throw std::runtime_error("Splits must end with the number of values");
  std::vector<Counts> per_batch(splits.size() - 1);
  std::size_t batch = 0;
  for (long i = 0; i < num_values; i++) {
    while (i >= splits.at(batch)) batch++;
    per_batch[batch - 1][values[static_cast<std::size_t>(i)]] = 1;
  }
  return per_batch;
}

int main() {
  std::vector<long> values = {1, 1, 2, 3, 5, 8};
  std::vector<long> good = {0, 4, 6};
  std::vector<long> crafted = {3, 4, 6};
  try {
    std::printf("%zu\n", ragged_count(good, values).size());
    std::printf("%zu\n", ragged_count(crafted, values).size());
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}
