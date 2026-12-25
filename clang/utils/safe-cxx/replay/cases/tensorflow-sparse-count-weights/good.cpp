// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/commit/3cbb917b4714766030b28eba9fb41bb97ce9ee02
// fix: CVE-2020-15196: require the same shape
#include <cstdio>
#include <map>
#include <stdexcept>
#include <vector>

using Counts = std::map<long, float>;

struct SparseInput {
  std::vector<std::size_t> batches;
  std::vector<long> values;
  std::vector<float> weights;
};

std::vector<Counts> sparse_count(const SparseInput &input, std::size_t num_batches) {
  const bool use_weights = !input.weights.empty();
  if (use_weights && input.weights.size() != input.values.size())
    throw std::runtime_error("Weights and values must have the same shape");
  std::vector<Counts> per_batch(num_batches);
  for (std::size_t i = 0; i < input.values.size(); i++) {
    const float weight = use_weights ? input.weights[i] : 1.0f;
    per_batch.at(input.batches.at(i))[input.values[i]] += weight;
  }
  return per_batch;
}

int main() {
  SparseInput input;
  for (std::size_t i = 0; i < 24; i++) {
    input.batches.push_back(i % 2);
    input.values.push_back(static_cast<long>(i % 5));
  }
  try {
    std::printf("%zu\n", sparse_count(input, 2).size());
    input.weights = std::vector<float>(3, 0.5f);
    std::printf("%zu\n", sparse_count(input, 2).size());
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}
