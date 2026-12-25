// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/security/advisories/GHSA-9xh4-23q4-v6wr
// fix: require equal sizes
#include <cstdio>
#include <vector>

float batch_norm(const std::vector<float> &x, const std::vector<float> &scale, const std::vector<float> &offset) {
  if (scale.size() != x.size() || offset.size() != x.size()) return 0;
  float sum = 0;
  for (std::size_t c = 0; c < x.size(); ++c) sum += x[c] * scale[c] + offset[c];
  return sum;
}

int main() {
  std::vector<float> x(6, 0.5f), scale(1, 0.0f), offset(1, 0.0f);
  std::printf("%f\n", static_cast<double>(batch_norm(x, scale, offset)));
}
