// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/commit/390611e0d45c5793c7066110af37c8514e6a6c54
// fix: CVE-2020-15195: check each index
#include <cstdio>
#include <stdexcept>
#include <vector>

struct Gradients {
  std::vector<float> values;
  float default_value = 0;
};

Gradients sparse_fill_empty_rows_grad(const std::vector<long> &reverse_index_map, const std::vector<float> &grad_values) {
  const long n = static_cast<long>(grad_values.size());
  std::vector<char> visited(grad_values.size());
  Gradients out;
  for (long index : reverse_index_map) {
    if (index < 0 || index >= n) throw std::runtime_error("Elements in reverse index must be in [0, n)");
    out.values.push_back(grad_values[static_cast<std::size_t>(index)]);
    if (index < n) visited[static_cast<std::size_t>(index)] = 1;
  }
  for (std::size_t i = 0; i < visited.size(); i++)
    if (!visited[i]) out.default_value += grad_values[i];
  return out;
}

int main() {
  std::vector<float> grad_values(16, 0.5f);
  try {
    std::vector<long> map = {0, 1, 5};
    std::printf("%.1f\n", sparse_fill_empty_rows_grad(map, grad_values).default_value);
    std::vector<long> crafted = {2, 17};
    std::printf("%.1f\n", sparse_fill_empty_rows_grad(crafted, grad_values).default_value);
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}
