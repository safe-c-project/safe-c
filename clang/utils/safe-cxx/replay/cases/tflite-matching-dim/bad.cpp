// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/commit/8ee24e7949a203d234489f9da2c5bf45a7d5157d
// cause: CVE-2020-15208: the common size of two tensors is taken from the first one, although the second can be smaller
#include <algorithm>
#include <cstdio>
#include <vector>

struct Tensor {
  std::vector<int> dims;
  std::vector<float> data;
};

int matching_dim(const Tensor &a, std::size_t i, const Tensor &b, std::size_t j) {
  // A debug build checks here that the two sizes are equal.
  return a.dims.at(i);
}

std::vector<float> multiply(const Tensor &a, const Tensor &b) {
  const int size = matching_dim(a, 0, b, 0);
  std::vector<float> out;
  for (int i = 0; i < size; i++) {
    const std::size_t at = static_cast<std::size_t>(i);
    out.push_back(a.data[at] * b.data[at]);
  }
  return out;
}

Tensor make_tensor(int size, float value) {
  Tensor t;
  t.dims.push_back(size);
  t.data.resize(static_cast<std::size_t>(size), value);
  return t;
}

int main() {
  std::printf("%zu\n", multiply(make_tensor(8, 2), make_tensor(8, 3)).size());
  std::printf("%zu\n", multiply(make_tensor(64, 2), make_tensor(8, 3)).size());
}
