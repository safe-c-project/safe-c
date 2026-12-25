// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/security/advisories/GHSA-9xh4-23q4-v6wr
// cause: CVE-2021-29583: scale and offset may be shorter than the channel count the loop runs to
#include <cstdio>
#include <vector>

float batch_norm(const std::vector<float> &x, const std::vector<float> &scale, const std::vector<float> &offset) {
  float sum = 0;
  for (std::size_t c = 0; c < x.size(); ++c) sum += x[c] * scale[c] + offset[c];
  return sum;
}

int main() {
  std::vector<float> x(6, 0.5f), scale(1, 0.0f), offset(1, 0.0f);
  std::printf("%f\n", static_cast<double>(batch_norm(x, scale, offset)));
}
