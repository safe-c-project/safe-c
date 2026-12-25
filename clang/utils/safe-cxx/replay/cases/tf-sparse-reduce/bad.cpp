// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/security/advisories/GHSA-cgfm-62j4-v4rf
// cause: CVE-2021-37635: indices of a sparse tensor are used without checking them against the dense shape
#include <cstdio>
#include <vector>

struct SparseTensor {
  std::vector<std::vector<int>> indices;
  std::vector<float> values;
  std::vector<int> dense_shape;
};

std::vector<float> reduce_sum(const SparseTensor &t) {
  std::vector<float> out(static_cast<std::size_t>(t.dense_shape[0]), 0.0f);
  for (std::size_t i = 0; i < t.values.size(); ++i) {
    int row = t.indices[i][0];
    out[static_cast<std::size_t>(row)] += t.values[i];
  }
  return out;
}

int main() {
  SparseTensor t;
  t.indices.push_back(std::vector<int>(3, 773));
  t.values.push_back(1.0f);
  t.dense_shape.push_back(337);
  std::printf("%f\n", static_cast<double>(reduce_sum(t)[0]));
}
